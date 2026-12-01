// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/WeakInterfacePtr.h"
#include "VoxtaRuntimeData.h"
#include "CharacterSubsystem.generated.h"

class IVoxtaClient;
class UVoxtaAudioPlaybackHandler;
struct FVoxtaCharacterData;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnActiveNpcChanged, APawn*);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnChatLoadingProgress, const FText&, float);
DECLARE_MULTICAST_DELEGATE(FOnChatStarted);
DECLARE_MULTICAST_DELEGATE(FOnChatEnded);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnTranscriptEntryAdded, const FText&, const FText&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnReplyChunkReceived, const FVoxtaReplyChunkData&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnReplyEnded, const FString&);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnReplyCancelled, const FString&, const FString&);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnTranscriptChunkAdded, const FText&, const FString&, const FString&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTranscriptEntryFinalized, const FString&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnSpeechPlaybackFinished, const FString&);

/**
 * High-level subsystem for Voxta integration.
 *
 * Provides simplified interface and allows for binding APawns to VoxtaCharacters.
 *
 * Is persistent ONLY within the loaded level.
 */
UCLASS()
class UNREALVOXTA_API UCharacterSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// Forwarded events
	FOnChatLoadingProgress m_OnChatLoadingProgress;
	FOnChatStarted m_OnChatStarted;
	FOnChatEnded m_OnChatEnded;
	FOnTranscriptEntryAdded m_OnTranscriptEntryAdded;
	FOnReplyChunkReceived m_OnReplyChunkReceived;
	FOnReplyEnded m_OnReplyEnded;
	FOnReplyCancelled m_OnReplyCancelled;
	FOnTranscriptChunkAdded m_OnTranscriptChunkAdded;
	FOnTranscriptEntryFinalized m_OnTranscriptEntryFinalized;
	FOnSpeechPlaybackFinished m_OnSpeechPlaybackFinished;

	virtual bool ShouldCreateSubsystem(UObject* outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	// Pawn mapping
	bool TryRegisterNPC(APawn* npc, const FString& characterId);
	bool TryRegisterNPC(APawn* npc, const FVoxtaCharacterData& voxtaCharData);
	bool RegisterPawn(APawn* pawn, const FString& characterId);
	bool IsNpcRegistered(const APawn* conversableNPC) const;
	void UnregisterNPC(APawn* npc);
	APawn* FindPawnByCharacterId(const FString& characterId) const;

	// Forwarded user interactions
	bool TryStartConversation(APawn* npc);
	void StopConversation() const;
	void SubmitMessageFromPlayer(const FText& messageText) const;
	void NotifyPlaybackComplete(const FString& messageId) const;
	const FVoxtaActiveReplyData* GetActiveReply() const;

	// APawn related utility
	APawn* GetCurrentConversationNpc() const;
	bool IsInOngoingConversation() const;
	APawn* TryGetNearestNPC(const APawn* player) const;
	bool IsPlayingSpeechAudio() const;

private:
	void OnVoxtaCharactersLoaded(const TConstArrayView<FVoxtaCharacterData>& loadedCharacters);
	void OnSpeechPlaybackFinished(const FString& messageId);

	UPROPERTY(Transient)
	TMap<TWeakObjectPtr<APawn>, FString> m_registeredNpcs;
	UPROPERTY(Transient)
	TObjectPtr<UVoxtaAudioPlaybackHandler> m_audioPlaybackHandler;

	TWeakInterfacePtr<IVoxtaClient> m_voxtaClient;
	FDelegateHandle m_charactersLoadedHandle;
	FDelegateHandle m_chatStartedHandle;
	FDelegateHandle m_chatLoadingHandle;
	FDelegateHandle m_chatEndedHandle;
	FDelegateHandle m_replyStartedHandle;
	FDelegateHandle m_userMessageHandle;
	FDelegateHandle m_replyChunkHandle;
	FDelegateHandle m_replyEndedHandle;
	FDelegateHandle m_replyCancelledHandle;
};
