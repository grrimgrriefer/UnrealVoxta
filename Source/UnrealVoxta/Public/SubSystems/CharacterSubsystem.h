// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/WeakInterfacePtr.h"
#include "CharacterSubsystem.generated.h"

class IVoxtaClient;
struct FVoxtaCharacterData;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnActiveNpcChanged, APawn*);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnChatLoadingProgress, const FText&, float);
DECLARE_MULTICAST_DELEGATE(FOnChatStarted);
DECLARE_MULTICAST_DELEGATE(FOnChatEnded);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnTranscriptEntryAdded, const FText&, const FText&);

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

	virtual bool ShouldCreateSubsystem(UObject* outer) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	// Pawn mapping
	bool TryRegisterNPC(APawn* npc, const FVoxtaCharacterData& voxtaChardata);
	bool IsNpcRegistered(const APawn* conversableNPC) const;
	void UnregisterNPC(APawn* npc);
	APawn* FindPawnByCharacterId(const FString& characterId) const;

	// Forwarded user interactions
	bool TryStartConversation(APawn* npc);
	void StopConversation() const;
	void SubmitMessageFromPlayer(const FText& messageText) const;

	// APawn related utility
	APawn* GetCurrentConversationNpc() const;
	bool IsInOngoingConversation() const;
	APawn* TryGetNearestNPC(const APawn* player) const;

private:
	UPROPERTY(Transient)
	TMap<TWeakObjectPtr<APawn>, FString> m_registeredNpcs;

	TWeakInterfacePtr<IVoxtaClient> m_voxtaClient;
	FDelegateHandle m_chatStartedHandle;
	FDelegateHandle m_chatLoadingHandle;
	FDelegateHandle m_chatEndedHandle;
	FDelegateHandle m_userMessageHandle;
};
