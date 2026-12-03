// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "Audio/VoxtaAudioPlaybackHandler.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Pawn.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Interfaces/VoxtaCharacter.h"
#include "Sound/SoundWaveProcedural.h"
#include "VoxtaGlobals.h"
#include "VoxtaPluginSettings.h"
#include "VoxtaRuntimeData.h"

#pragma region FTickableGameObject
void UVoxtaAudioPlaybackHandler::Tick(float deltaTime)
{
	if (!m_isPlaying)
	{
		return;
	}

	m_playbackTimer += deltaTime;

	if (m_allChunksReceived && (m_pendingDownloadsCount == 0) && m_downloadedAudioChunks.IsEmpty())
	{
		const bool isBufferDrained = !m_soundWaveProcedural || (m_soundWaveProcedural->GetAvailableAudioByteCount() == 0);
		const bool isDurationElapsed = m_playbackTimer >= m_totalQueuedDuration;

		if (isBufferDrained && isDurationElapsed)
		{
			UE_LOGFMT(LogVoxta, Log, "[{0}] Playback complete for message {1}", StaticClass()->GetName(), m_currentMessageId);
			StopPlayback();
			ResetState();
			m_OnPlaybackFinished.Broadcast(m_currentMessageId);
		}
	}
}
ETickableTickType UVoxtaAudioPlaybackHandler::GetTickableTickType() const
{
	return ETickableTickType::Conditional;
}
TStatId UVoxtaAudioPlaybackHandler::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UVoxtaAudioPlaybackHandler, STATGROUP_Tickables);
}
bool UVoxtaAudioPlaybackHandler::IsTickableWhenPaused() const
{
	return false;
}
bool UVoxtaAudioPlaybackHandler::IsTickableInEditor() const
{
	return false;
}
bool UVoxtaAudioPlaybackHandler::IsTickable() const
{
	return !HasAnyFlags(RF_ClassDefaultObject) && m_isPlaying;
}
#pragma endregion FTickableGameObject

void UVoxtaAudioPlaybackHandler::Initialize(const FString& serverHost, uint16 serverPort)
{
	ensureAlways(!serverHost.IsEmpty());
	m_serverHost = serverHost;
	m_serverPort = serverPort;
}
void UVoxtaAudioPlaybackHandler::StartReply(const FString& messageId, const FString& senderId, APawn* speakerPawn)
{
	StopPlayback();
	ResetState();

	ensureAlways(IsValid(speakerPawn));
	if (!IsValid(speakerPawn))
	{
		UE_LOGFMT(LogVoxta, Error, "[{0}] StartReply {1} failed, speaker Pawn {2} is invalid.", StaticClass()->GetName(), messageId, senderId);
		return;
	}
	IVoxtaCharacter* voxtaChar = Cast<IVoxtaCharacter>(speakerPawn);
	ensureAlways(voxtaChar != nullptr);
	if (voxtaChar == nullptr)
	{
		UE_LOGFMT(LogVoxta, Error, "[{0}] StartReply {1} failed, speaker Pawn {3} is not an IVoxtaCharacter.", StaticClass()->GetName(), messageId, senderId);
		return;
	}

	m_currentMessageId = messageId;
	m_currentSenderId = senderId;
	m_speakerPawn = speakerPawn;
	m_activeAudioComponent = voxtaChar->GetVoiceAudioComponent();
	ensureAlways(m_activeAudioComponent.IsValid());
}
void UVoxtaAudioPlaybackHandler::ProcessReplyChunk(const FVoxtaReplyChunkData& chunkData)
{
	if (chunkData.m_MessageId != m_currentMessageId)
	{
		UE_LOGFMT(LogVoxta, Error, "[{0}] ProcessReplyChunk received a chunk that does not belong to the current message.", StaticClass()->GetName());
		return;
	}

	const UVoxtaPluginSettings* settings = GetDefault<UVoxtaPluginSettings>();
	const bool audioEnabled = !settings || settings->m_EnableTtsAudioPlayback;
	const int chunkIndex = m_chunkSequenceCounter++;

	if (!audioEnabled || chunkData.m_AudioUrl.IsEmpty())
	{
		FPcmChunkData emptyChunk;
		emptyChunk.m_IsEmpty = true;
		m_downloadedAudioChunks.Add(chunkIndex, MoveTemp(emptyChunk));
		PumpAudioQueue();
		return;
	}

	m_hasAnyAudio = true;
	m_pendingDownloadsCount += 1;

	FString fullUrl = chunkData.m_AudioUrl;
	if (!fullUrl.StartsWith(TEXT("http://")) && !fullUrl.StartsWith(TEXT("https://")))
	{
		const FString normalizedPath = fullUrl.StartsWith(TEXT("/")) ? fullUrl : (TEXT("/") + fullUrl);
		fullUrl = FString::Printf(TEXT("http://%s:%d%s"), *m_serverHost, m_serverPort, *normalizedPath);
	}

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> httpRequest = FHttpModule::Get().CreateRequest();
	httpRequest->SetVerb(TEXT("GET"));
	httpRequest->SetURL(fullUrl);
	httpRequest->OnProcessRequestComplete().BindUObject(
		this,
		&UVoxtaAudioPlaybackHandler::OnAudioChunkDownloaded,
		chunkData.m_MessageId,
		chunkIndex,
		chunkData.m_AudioUrl
	);
	httpRequest->ProcessRequest();
}
void UVoxtaAudioPlaybackHandler::FinalizeReply(const FString& messageId)
{
	if (messageId != m_currentMessageId)
	{
		return;
	}

	m_allChunksReceived = true;

	if (!m_hasAnyAudio)
	{
		UE_LOGFMT(LogVoxta, Log, "[{0}] No audio chunks for message {1}, completing immediately.", StaticClass()->GetName(), messageId);
		const FString finishedMessageId = m_currentMessageId;
		ResetState();
		m_OnPlaybackFinished.Broadcast(finishedMessageId);
		return;
	}

	PumpAudioQueue();
}
void UVoxtaAudioPlaybackHandler::CancelPlayback()
{
	StopPlayback();
	ResetState();
}
bool UVoxtaAudioPlaybackHandler::IsPlayingAudio() const
{
	return m_isPlaying;
}
void UVoxtaAudioPlaybackHandler::OnAudioChunkDownloaded(
	FHttpRequestPtr request,
	FHttpResponsePtr response,
	bool isConnectedSuccessfully,
	FString messageId,
	int chunkIndex,
	FString audioUrl)
{
	if (messageId != m_currentMessageId)
	{
		return;
	}

	m_pendingDownloadsCount -= 1;

	FPcmChunkData chunk;
	if (isConnectedSuccessfully && response.IsValid() && response->GetResponseCode() == 200)
	{
		const TArray<uint8>& rawBytes = response->GetContent();
		int defaultSampleRate = 24000;
		int defaultChannels = 1;
		ParseQueryParameters(audioUrl, defaultSampleRate, defaultChannels);

		if (ParseWavOrPcm(rawBytes.GetData(),
			rawBytes.Num(),
			defaultSampleRate,
			defaultChannels,
			chunk.m_SampleRate,
			chunk.m_NumChannels,
			chunk.m_PcmBytes))
		{
			chunk.m_IsEmpty = (chunk.m_PcmBytes.Num() == 0);
		}
		else
		{
			chunk.m_IsEmpty = true;
		}
	}
	else
	{
		UE_LOGFMT(LogVoxta, Warning, "[{0}] Failed downloading TTS audio chunk from {1}", StaticClass()->GetName(), audioUrl);
		chunk.m_IsEmpty = true;
	}

	m_downloadedAudioChunks.Add(chunkIndex, MoveTemp(chunk));
	PumpAudioQueue();
}
void UVoxtaAudioPlaybackHandler::PumpAudioQueue()
{
	while (m_downloadedAudioChunks.Contains(m_nextPlayChunkIndex))
	{
		FPcmChunkData chunk = m_downloadedAudioChunks.FindAndRemoveChecked(m_nextPlayChunkIndex);
		++m_nextPlayChunkIndex;

		if (chunk.m_IsEmpty || chunk.m_PcmBytes.IsEmpty())
		{
			continue;
		}

		if (!m_soundWaveProcedural)
		{
			m_soundWaveProcedural = NewObject<USoundWaveProcedural>(this);
			m_soundWaveProcedural->SetSampleRate(chunk.m_SampleRate);
			m_soundWaveProcedural->NumChannels = chunk.m_NumChannels;
			m_soundWaveProcedural->Duration = INDEFINITELY_LOOPING_DURATION;
			m_soundWaveProcedural->bLooping = false;
			m_soundWaveProcedural->bCanProcessAsync = true;
			m_soundWaveProcedural->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
		}

		m_soundWaveProcedural->QueueAudio(chunk.m_PcmBytes.GetData(), chunk.m_PcmBytes.Num());

		constexpr int32 bytesPerSample = sizeof(int16);
		const int32 bytesPerSec = chunk.m_SampleRate * chunk.m_NumChannels * bytesPerSample;
		if (bytesPerSec > 0)
		{
			m_totalQueuedDuration += static_cast<float>(chunk.m_PcmBytes.Num()) / static_cast<float>(bytesPerSec);
		}

		if (!m_hasStartedAudioComponent && m_activeAudioComponent.IsValid())
		{
			m_activeAudioComponent->SetSound(m_soundWaveProcedural);
			m_activeAudioComponent->Play();
			m_hasStartedAudioComponent = true;
			m_isPlaying = true;
		}
	}

	if (m_allChunksReceived && m_pendingDownloadsCount == 0 && m_downloadedAudioChunks.IsEmpty() && !m_isPlaying)
	{
		UE_LOGFMT(LogVoxta, Log, "[{0}] All chunks downloaded but nothing played for message {1}",
			StaticClass()->GetName(), m_currentMessageId);
		const FString finishedMessageId = m_currentMessageId;
		ResetState();
		m_OnPlaybackFinished.Broadcast(finishedMessageId);
	}
}
void UVoxtaAudioPlaybackHandler::StopPlayback()
{
	if (m_activeAudioComponent.IsValid())
	{
		m_activeAudioComponent->Stop();
	}
	if (m_soundWaveProcedural)
	{
		m_soundWaveProcedural->ResetAudio();
		m_soundWaveProcedural = nullptr;
	}
	m_isPlaying = false;
	m_hasStartedAudioComponent = false;
}
void UVoxtaAudioPlaybackHandler::ResetState()
{
	m_currentMessageId.Empty();
	m_currentSenderId.Empty();
	m_speakerPawn = nullptr;
	m_activeAudioComponent = nullptr;
	m_downloadedAudioChunks.Empty();
	m_chunkSequenceCounter = 0;
	m_nextPlayChunkIndex = 0;
	m_pendingDownloadsCount = 0;
	m_totalQueuedDuration = 0.0f;
	m_playbackTimer = 0.0f;
	m_hasAnyAudio = false;
	m_allChunksReceived = false;
	m_isPlaying = false;
	m_hasStartedAudioComponent = false;
}
bool UVoxtaAudioPlaybackHandler::ParseWavOrPcm(
	const uint8* data,
	int dataSize,
	int defaultSampleRate,
	int defaultChannels,
	int& outSampleRate,
	int& outChannels,
	TArray<uint8>& outPcmBytes)
{
	if (!data || dataSize <= 0)
	{
		return false;
	}

	if (dataSize >= 44 && FMemory::Memcmp(data, "RIFF", 4) == 0 && FMemory::Memcmp(data + 8, "WAVE", 4) == 0)
	{
		int32 pos = 12;
		const uint8* pcmStart = nullptr;
		int32 pcmSize = 0;
		outSampleRate = defaultSampleRate;
		outChannels = defaultChannels;

		while (pos + 8 <= dataSize)
		{
			const uint8* chunkId = data + pos;
			uint32 chunkSize = 0;
			FMemory::Memcpy(&chunkSize, data + pos + 4, sizeof(uint32));
			const int32 chunkDataPos = pos + 8;

			if (FMemory::Memcmp(chunkId, "fmt ", 4) == 0 && chunkDataPos + 16 <= dataSize)
			{
				uint16 channels = 1;
				uint32 sampleRate = defaultSampleRate;
				FMemory::Memcpy(&channels, data + chunkDataPos + 2, sizeof(uint16));
				FMemory::Memcpy(&sampleRate, data + chunkDataPos + 4, sizeof(uint32));

				outChannels = channels;
				outSampleRate = sampleRate;

				pos = chunkDataPos + static_cast<int32>(chunkSize);
				if (chunkSize % 2 != 0)
				{
					pos++;
				}
			}
			else if (FMemory::Memcmp(chunkId, "data", 4) == 0)
			{
				pcmStart = data + chunkDataPos;
				const int32 availableBytes = dataSize - chunkDataPos;

				// 0xFFFFFFFF or 0 indicates streaming/unknown chunk size; read remaining available bytes
				if (chunkSize == 0xFFFFFFFF || chunkSize == 0 || static_cast<int64>(chunkSize) > availableBytes)
				{
					pcmSize = FMath::Max(0, availableBytes);
				}
				else
				{
					pcmSize = static_cast<int32>(chunkSize);
				}

				// The audio data extends from here. Stop parsing to avoid treating PCM samples as RIFF headers.
				break;
			}
			else
			{
				// Skip metadata chunks (e.g. JUNK, LIST, bext)
				if (chunkSize == 0 || chunkDataPos + static_cast<int64>(chunkSize) > dataSize)
				{
					break;
				}

				pos = chunkDataPos + static_cast<int32>(chunkSize);
				if (chunkSize % 2 != 0)
				{
					pos++;
				}
			}
		}

		if (pcmStart && pcmSize > 0)
		{
			outPcmBytes.SetNumUninitialized(pcmSize);
			FMemory::Memcpy(outPcmBytes.GetData(), pcmStart, pcmSize);
			return true;
		}
	}

	// Fallback for headerless raw PCM (used by providers like F5-TTS)
	outSampleRate = defaultSampleRate;
	outChannels = defaultChannels;
	outPcmBytes.SetNumUninitialized(dataSize);
	FMemory::Memcpy(outPcmBytes.GetData(), data, dataSize);
	return true;
}
void UVoxtaAudioPlaybackHandler::ParseQueryParameters(
	const FString& url,
	int32& outSampleRate,
	int32& outChannels)
{
	auto ExtractParam = [&url](const FString& key, int32& outVal)
	{
		const int32 keyIndex = url.Find(key + TEXT("="));
		if (keyIndex != INDEX_NONE)
		{
			const int32 valStart = keyIndex + key.Len() + 1;
			int32 valEnd = url.Find(TEXT("&"), ESearchCase::IgnoreCase, ESearchDir::FromStart, valStart);
			if (valEnd == INDEX_NONE)
			{
				valEnd = url.Len();
			}
			const FString sub = url.Mid(valStart, valEnd - valStart);
			if (sub.IsNumeric())
			{
				outVal = FCString::Atoi(*sub);
			}
		}
	};

	ExtractParam(TEXT("sr"), outSampleRate);
	ExtractParam(TEXT("chan"), outChannels);
}
