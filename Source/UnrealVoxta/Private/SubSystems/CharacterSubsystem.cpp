// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "SubSystems/CharacterSubsystem.h"
#include "VoxtaClientState.h"
#include "VoxtaGlobals.h"
#include "Audio/VoxtaAudioPlaybackHandler.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/VoxtaCharacter.h"
#include "Interfaces/VoxtaClient.h"
#include "VoxtaUserConfiguration.h"

bool UCharacterSubsystem::ShouldCreateSubsystem(UObject* outer) const
{
	if (!Super::ShouldCreateSubsystem(outer))
	{
		return false;
	}

	const UWorld* world = Cast<UWorld>(outer);
	return world && world->IsGameWorld();
}
void UCharacterSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	m_voxtaClient = IVoxtaClient::Get(GetWorld());
	ensureAlways(m_voxtaClient.IsValid());
	if (m_voxtaClient.IsValid())
	{
		m_voxtaClient->EnsureConnectionWithServer();

		m_audioPlaybackHandler = NewObject<UVoxtaAudioPlaybackHandler>(this);
		const FVoxtaUserConfiguration& userConfig = m_voxtaClient->GetUserConfiguration();
		m_audioPlaybackHandler->Initialize(userConfig.m_VoxtaServerIpv4, userConfig.m_VoxtaServerPort);
		m_audioPlaybackHandler->m_OnPlaybackFinished.AddUObject(this, &UCharacterSubsystem::OnSpeechPlaybackFinished);

		m_charactersLoadedHandle = m_voxtaClient->OnCharactersLoaded().AddUObject(
			this,
			&UCharacterSubsystem::OnVoxtaCharactersLoaded
		);
		m_chatLoadingHandle = m_voxtaClient->OnChatLoadingProgress().AddLambda(
			[this](const FText& statusText, float progress)
			{
				m_OnChatLoadingProgress.Broadcast(statusText, progress);
			});
		m_chatStartedHandle = m_voxtaClient->OnChatStarted().AddLambda(
			[this](const FString& chatId)
			{
				m_OnChatStarted.Broadcast();
			});
		m_chatEndedHandle = m_voxtaClient->OnChatEnded().AddLambda(
			[this]()
			{
				m_OnChatEnded.Broadcast();
			});
		m_replyStartedHandle = m_voxtaClient->OnReplyStarted().AddLambda(
			[this](const FString& messageId, const FString& senderId)
			{
				APawn* speakerPawn = FindPawnByCharacterId(senderId);
				if (!speakerPawn)
				{
					speakerPawn = GetCurrentConversationNpc();
				}
				ensureAlways(m_audioPlaybackHandler);
				m_audioPlaybackHandler->StartReply(messageId, senderId, speakerPawn);
			});
		m_userMessageHandle = m_voxtaClient->OnUserMessageReceived().AddLambda(
			[this](const FText& messageText)
			{
				m_OnTranscriptEntryAdded.Broadcast(FText::FromString(m_voxtaClient->GetUserName()), messageText);
			});
		m_replyChunkHandle = m_voxtaClient->OnReplyChunkReceived().AddLambda(
			[this](const FVoxtaReplyChunkData& chunkData)
			{
				m_OnReplyChunkReceived.Broadcast(chunkData);
				ensureAlways(m_audioPlaybackHandler);
				m_audioPlaybackHandler->ProcessReplyChunk(chunkData);

				if (!chunkData.m_Text.IsEmpty())
				{
					FText speakerName = NSLOCTEXT("NPC", "DefaultSpeakerName", "NPC");
					if (const FVoxtaCharacterData* charData = m_voxtaClient->TryGetCharacterById(chunkData.m_SenderId))
					{
						speakerName = FText::FromString(charData->m_Name);
					}
					m_OnTranscriptChunkAdded.Broadcast(speakerName, chunkData.m_MessageId, chunkData.m_Text);
				}
			});
		m_replyEndedHandle = m_voxtaClient->OnReplyEnded().AddLambda(
			[this](const FString& messageId)
			{
				m_OnReplyEnded.Broadcast(messageId);
				m_OnTranscriptEntryFinalized.Broadcast(messageId);

				ensureAlways(m_audioPlaybackHandler);
				m_audioPlaybackHandler->FinalizeReply(messageId);
			});
		m_replyCancelledHandle = m_voxtaClient->OnReplyCancelled().AddLambda(
			[this](const FString& messageId, const FString& reason)
			{
				m_OnReplyCancelled.Broadcast(messageId, reason);
				m_OnTranscriptEntryFinalized.Broadcast(messageId);

				ensureAlways(m_audioPlaybackHandler);
				m_audioPlaybackHandler->CancelPlayback();
			});

		const TConstArrayView<FVoxtaCharacterData> availableCharacters = m_voxtaClient->GetAvailableCharacters();
		if (!availableCharacters.IsEmpty())
		{
			OnVoxtaCharactersLoaded(availableCharacters);
		}
	}
}
void UCharacterSubsystem::Deinitialize()
{
	if (m_audioPlaybackHandler)
	{
		m_audioPlaybackHandler->CancelPlayback();
		m_audioPlaybackHandler->m_OnPlaybackFinished.RemoveAll(this);
		m_audioPlaybackHandler = nullptr;
	}

	if (m_voxtaClient.IsValid())
	{
		if (m_charactersLoadedHandle.IsValid())
		{
			m_voxtaClient->OnCharactersLoaded().Remove(m_charactersLoadedHandle);
			m_charactersLoadedHandle.Reset();
		}
		if (m_chatLoadingHandle.IsValid())
		{
			m_voxtaClient->OnChatLoadingProgress().Remove(m_chatLoadingHandle);
			m_chatLoadingHandle.Reset();
		}
		if (m_chatStartedHandle.IsValid())
		{
			m_voxtaClient->OnChatStarted().Remove(m_chatStartedHandle);
			m_chatStartedHandle.Reset();
		}
		if (m_chatEndedHandle.IsValid())
		{
			m_voxtaClient->OnChatEnded().Remove(m_chatEndedHandle);
			m_chatEndedHandle.Reset();
		}
		if (m_replyStartedHandle.IsValid())
		{
			m_voxtaClient->OnReplyStarted().Remove(m_replyStartedHandle);
			m_replyStartedHandle.Reset();
		}
		if (m_userMessageHandle.IsValid())
		{
			m_voxtaClient->OnUserMessageReceived().Remove(m_userMessageHandle);
			m_userMessageHandle.Reset();
		}
		if (m_replyChunkHandle.IsValid())
		{
			m_voxtaClient->OnReplyChunkReceived().Remove(m_replyChunkHandle);
			m_replyChunkHandle.Reset();
		}
		if (m_replyEndedHandle.IsValid())
		{
			m_voxtaClient->OnReplyEnded().Remove(m_replyEndedHandle);
			m_replyEndedHandle.Reset();
		}
		if (m_replyCancelledHandle.IsValid())
		{
			m_voxtaClient->OnReplyCancelled().Remove(m_replyCancelledHandle);
			m_replyCancelledHandle.Reset();
		}
	}
	Super::Deinitialize();
}
bool UCharacterSubsystem::TryRegisterNPC(APawn* npc, const FString& characterId)
{
	ensureAlways(IsValid(npc));
	ensureAlways(!characterId.IsEmpty());
	ensureAlways(m_voxtaClient.IsValid());

	if (!IsValid(npc) || characterId.IsEmpty() || !m_voxtaClient.IsValid())
	{
		return false;
	}

	if (m_registeredNpcs.Contains(npc))
	{
		UE_LOGFMT(LogVoxta, Error, "[{0}] Pawn {1} cannot be registered to {2} as it was already registered to {3}.",
			StaticClass()->GetName(),
			npc->GetName(),
			characterId,
			m_registeredNpcs[npc]);
		return false;
	}
	else
	{
		const TWeakObjectPtr<APawn>* previousPawn = m_registeredNpcs.FindKey(characterId);
		if (previousPawn != nullptr)
		{
			if (!previousPawn->IsValid())
			{
				UE_LOGFMT(LogVoxta, Error, "[{0}] Pawn {1} cannot be registered to {2}. Another pawn has already been registered to it but has been deleted?",
					StaticClass()->GetName(),
					npc->GetName(),
					characterId
				);
			}
			else
			{
				UE_LOGFMT(LogVoxta, Error, "[{0}] Pawn {1} cannot be registered to {2}. Another pawn has already been registered to it but has been deleted?",
					StaticClass()->GetName(),
					npc->GetName(),
					characterId,
					previousPawn->Get()->GetName()
				);
			}

			return false;
		}
	}

	m_registeredNpcs.Add(npc, characterId);

	if (const FVoxtaCharacterData* charData = m_voxtaClient->TryGetCharacterById(characterId))
	{
		if (IVoxtaCharacter* voxtaChar = Cast<IVoxtaCharacter>(npc))
		{
			voxtaChar->OnRegistered(*charData);
		}
	}

	return true;
}
bool UCharacterSubsystem::TryRegisterNPC(APawn* npc, const FVoxtaCharacterData& voxtaCharData)
{
	return TryRegisterNPC(npc, voxtaCharData.m_Id);
}
bool UCharacterSubsystem::RegisterPawn(APawn* pawn, const FString& characterId)
{
	return TryRegisterNPC(pawn, characterId);
}
bool UCharacterSubsystem::IsNpcRegistered(const APawn* npc) const
{
	return m_registeredNpcs.Contains(npc);
}
void UCharacterSubsystem::UnregisterNPC(APawn* npc)
{
	ensureAlways(IsValid(npc));

	if (m_registeredNpcs.Remove(npc) > 0)
	{
		if (IVoxtaCharacter* voxtaChar = Cast<IVoxtaCharacter>(npc))
		{
			voxtaChar->OnUnregistered();
		}
	}
	else
	{
		UE_LOGFMT(LogVoxta, Warning, "[{0}] Pawn {1} cannot be unregistered, as it was not registered?", StaticClass()->GetName(), npc->GetName());
	}
}
APawn* UCharacterSubsystem::FindPawnByCharacterId(const FString& characterId) const
{
	ensureAlways(!characterId.IsEmpty());

	for (const auto& [weakPawn, registeredId] : m_registeredNpcs)
	{
		if (registeredId.Equals(characterId, ESearchCase::IgnoreCase))
		{
			return weakPawn.Get();
		}
	}
	UE_LOGFMT(LogVoxta, Warning, "[{0}] Couldn't find Pawn for characterId {1}, was it not registered?", StaticClass()->GetName(), characterId);
	return nullptr;
}
bool UCharacterSubsystem::TryStartConversation(APawn* npc)
{
	ensureAlways(IsValid(npc));
	ensureAlways(m_voxtaClient.IsValid());

	const FString* characterId = m_registeredNpcs.Find(npc);
	if (!characterId)
	{
		UE_LOGFMT(LogVoxta, Warning, "[{0}] Pawn {1} cannot start conversation: not registered.",
			StaticClass()->GetName(), npc->GetName());
		return false;
	}

	return m_voxtaClient->TryStartChat(*characterId);
}
void UCharacterSubsystem::StopConversation() const
{
	if (m_voxtaClient.IsValid())
	{
		m_voxtaClient->StopChat();
	}
}
void UCharacterSubsystem::SubmitMessageFromPlayer(const FText& messageText) const
{
	ensureAlways(m_voxtaClient.IsValid());
	if (messageText.IsEmptyOrWhitespace())
	{
		return;
	}

	m_voxtaClient->TrySendUserTextMessage(messageText.ToString());
}
void UCharacterSubsystem::NotifyPlaybackComplete(const FString& messageId) const
{
	ensureAlways(m_voxtaClient.IsValid());
	if (!m_voxtaClient.IsValid() || messageId.IsEmpty())
	{
		return;
	}

	m_voxtaClient->TryNotifySpeechPlaybackComplete(messageId);
}
const FVoxtaActiveReplyData* UCharacterSubsystem::GetActiveReply() const
{
	return m_voxtaClient.IsValid() ? &m_voxtaClient->GetActiveReply() : nullptr;
}
APawn* UCharacterSubsystem::GetCurrentConversationNpc() const
{
	ensureAlways(m_voxtaClient.IsValid());
	const FString& activeCharId = m_voxtaClient->GetActiveCharacterId();
	if (activeCharId.IsEmpty())
	{
		return nullptr;
	}

	return FindPawnByCharacterId(activeCharId);
}
bool UCharacterSubsystem::IsInOngoingConversation() const
{
	ensureAlways(m_voxtaClient.IsValid());
	return m_voxtaClient->IsInOngoingConversation();
}
APawn* UCharacterSubsystem::TryGetNearestNPC(const APawn* player) const
{
	if (!IsValid(player))
	{
		return nullptr;
	}

	APawn* nearestNpc = nullptr;
	float minDistanceSq = FLT_MAX;
	const FVector playerLoc = player->GetActorLocation();

	for (const auto& [weakNpc, npcString] : m_registeredNpcs)
	{
		if (APawn* npc = weakNpc.Get())
		{
			const float distSq = FVector::DistSquared(playerLoc, npc->GetActorLocation());
			if (distSq < minDistanceSq)
			{
				minDistanceSq = distSq;
				nearestNpc = npc;
			}
		}
	}

	return nearestNpc;
}
bool UCharacterSubsystem::IsPlayingSpeechAudio() const
{
	ensureAlways(m_audioPlaybackHandler);
	return m_audioPlaybackHandler && m_audioPlaybackHandler->IsPlayingAudio();
}
void UCharacterSubsystem::OnVoxtaCharactersLoaded(const TConstArrayView<FVoxtaCharacterData>& loadedCharacters)
{
	ensureAlways(m_voxtaClient.IsValid());
	if (!m_voxtaClient.IsValid())
	{
		return;
	}

	for (const auto& [weakPawn, characterId] : m_registeredNpcs)
	{
		if (APawn* npc = weakPawn.Get())
		{
			if (const FVoxtaCharacterData* charData = m_voxtaClient->TryGetCharacterById(characterId))
			{
				if (IVoxtaCharacter* voxtaChar = Cast<IVoxtaCharacter>(npc))
				{
					voxtaChar->OnRegistered(*charData);
				}
			}
			else
			{
				UE_LOGFMT(LogVoxta, Warning, "[{0}] Pawn {1} was registered with character ID '{2}', but it was not found in loaded Voxta characters.",
					StaticClass()->GetName(),
					npc->GetName(),
					characterId
				);
			}
		}
	}
}
void UCharacterSubsystem::OnSpeechPlaybackFinished(const FString& messageId)
{
	m_OnSpeechPlaybackFinished.Broadcast(messageId);
	NotifyPlaybackComplete(messageId);
}
