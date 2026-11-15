// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "VoxtaClient.generated.h"

struct FVoxtaActiveChatSession;
struct FVoxtaActiveReplyData;
struct FVoxtaCharacterData;
struct FVoxtaReplyChunkData;
struct FVoxtaRuntimeData;
struct FGameplayTag;
struct FConstStructView;
struct FVoxtaUserConfiguration;
enum class VoxtaClientState : uint8;

UINTERFACE()
class UVoxtaClient : public UInterface
{
	GENERATED_BODY()
};

DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnVoxtaChatLoadingProgress,
	const FText& /*statusText*/,
	float /*progress*/
);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnVoxtaChatStarted,
	const FString& /*chatId*/
);
DECLARE_MULTICAST_DELEGATE(FOnVoxtaChatEnded);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnVoxtaCharactersLoaded,
	const TConstArrayView<FVoxtaCharacterData>& /*characters*/
);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnVoxtaUserMessageReceived,
	const FText& /*messageText*/
);
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnVoxtaReplyStarted,
	const FString& /*messageId*/,
	const FString& /*senderId*/
);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnVoxtaReplyChunkReceived,
	const FVoxtaReplyChunkData& /*chunkData*/
);
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnVoxtaReplyEnded,
	const FString& /*messageId*/
);
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnVoxtaReplyCancelled,
	const FString& /*messageId*/,
	const FString& /*reason*/
);

/**
 * Main subsystem for Voxta integration.
 *
 * Can be used if you don't intend on using APawns to map VoxtaCharacters onto via the UCharacterSubsystem.
 *
 * Is persistent across the entire gameinstance.
 */
class UNREALVOXTA_API IVoxtaClient
{
	GENERATED_BODY()

public:
	static IVoxtaClient* Get(const UObject* worldContextObject);

	virtual FOnVoxtaChatLoadingProgress& OnChatLoadingProgress() = 0;
	virtual FOnVoxtaChatStarted& OnChatStarted() = 0;
	virtual FOnVoxtaChatEnded& OnChatEnded() = 0;
	virtual FOnVoxtaCharactersLoaded& OnCharactersLoaded() = 0;
	virtual FOnVoxtaUserMessageReceived& OnUserMessageReceived() = 0;
	virtual FOnVoxtaReplyStarted& OnReplyStarted() = 0;
	virtual FOnVoxtaReplyChunkReceived& OnReplyChunkReceived() = 0;
	virtual FOnVoxtaReplyEnded& OnReplyEnded() = 0;
	virtual FOnVoxtaReplyCancelled& OnReplyCancelled() = 0;

	// General purpose
	virtual void EnsureConnectionWithServer() = 0;
	virtual bool TrySendFlowEvent(FGameplayTag tag, bool hasPayload, const FConstStructView& payload) = 0;

	// General states
	virtual bool AreServicesRunning() const = 0;
	virtual const TSet<VoxtaClientState>& GetStates() const = 0;
	virtual const FVoxtaUserConfiguration& GetUserConfiguration() const = 0;
	virtual const FString& GetUserName() const = 0;
	virtual TConstArrayView<FVoxtaCharacterData> GetAvailableCharacters() const = 0;
	virtual const FVoxtaCharacterData* TryGetCharacterById(const FString& charId) const = 0;

	// Chat-session specific states
	virtual const FVoxtaActiveChatSession& GetActiveChatSession() const = 0;
	virtual const FString& GetActiveCharacterId() const = 0;
	virtual bool IsInOngoingConversation() const = 0;
	virtual const FVoxtaActiveReplyData& GetActiveReply() const = 0;

	// Chat-session interactions
	virtual bool TryStartChat(const FString& characterId, const FString& contextText = FString()) = 0;
	virtual void StopChat() = 0;
	virtual bool TrySendUserTextMessage(const FString& messageText) = 0;
	virtual bool TryNotifySpeechPlaybackComplete(const FString& messageId) = 0;
};
