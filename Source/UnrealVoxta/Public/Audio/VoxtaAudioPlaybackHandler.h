// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Tickable.h"
#include "Interfaces/IHttpRequest.h"
#include "VoxtaAudioPlaybackHandler.generated.h"

class APawn;
class UAudioComponent;
class USoundWaveProcedural;
struct FVoxtaReplyChunkData;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnVoxtaAudioPlaybackFinished, const FString& /*messageId*/);

/**
 * Handles downloading, queuing, and playing streaming TTS audio from VoxtaServer.
 * Uses USoundWaveProcedural and UAudioComponent for spatialized or 2D voice playback.
 */
UCLASS()
class UNREALVOXTA_API UVoxtaAudioPlaybackHandler : public UObject, public FTickableGameObject
{
	GENERATED_BODY()

public:
	FOnVoxtaAudioPlaybackFinished m_OnPlaybackFinished;

#pragma region FTickableGameObject
	virtual void Tick(float deltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override;
	virtual bool IsTickableInEditor() const override;
	virtual bool IsTickable() const override;
#pragma endregion FTickableGameObject

	void Initialize(const FString& serverHost, uint16 serverPort);
	void StartReply(const FString& messageId, const FString& senderId, APawn* speakerPawn);
	void ProcessReplyChunk(const FVoxtaReplyChunkData& chunkData);
	void FinalizeReply(const FString& messageId);
	void CancelPlayback();
	bool IsPlayingAudio() const;

private:
	struct FPcmChunkData
	{
		int m_SampleRate = 24000;
		int m_NumChannels = 1;
		TArray<uint8> m_PcmBytes;
		bool m_IsEmpty = false;
	};

	void OnAudioChunkDownloaded(
		FHttpRequestPtr request,
		FHttpResponsePtr response,
		bool isConnectedSuccessfully,
		FString messageId,
		int chunkIndex,
		FString audioUrl
	);
	void PumpAudioQueue();
	void StopPlayback();
	void ResetState();
	static bool ParseWavOrPcm(
		const uint8* data,
		int dataSize,
		int defaultSampleRate,
		int defaultChannels,
		int& outSampleRate,
		int& outChannels,
		TArray<uint8>& outPcmBytes
	);
	static void ParseQueryParameters(const FString& url, int& outSampleRate, int& outChannel);

	UPROPERTY(Transient)
	TObjectPtr<USoundWaveProcedural> m_soundWaveProcedural = nullptr;
	UPROPERTY(Transient)
	TWeakObjectPtr<UAudioComponent> m_activeAudioComponent = nullptr;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> m_internal2dAudioComponent = nullptr;
	UPROPERTY(Transient)
	TWeakObjectPtr<APawn> m_speakerPawn = nullptr;

	FString m_serverHost;
	uint16 m_serverPort;
	FString m_currentMessageId;
	FString m_currentSenderId;

	TMap<int, FPcmChunkData> m_downloadedAudioChunks;
	int m_chunkSequenceCounter = 0;
	int m_nextPlayChunkIndex = 0;
	int m_pendingDownloadsCount = 0;

	float m_totalQueuedDuration = 0.0f;
	float m_playbackTimer = 0.0f;
	bool m_hasAnyAudio = false;
	bool m_allChunksReceived = false;
	bool m_isPlaying = false;
	bool m_hasStartedAudioComponent = false;
};
