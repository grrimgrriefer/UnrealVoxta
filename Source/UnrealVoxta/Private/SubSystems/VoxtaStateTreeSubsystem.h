// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "StateTreeExecutionContext.h"
#include "VoxtaRuntimeData.h"
#include "VoxtaUserConfiguration.h"
#include "Interfaces/VoxtaClient.h"
#include "VoxtaStateTreeSubsystem.generated.h"

struct FVoxtaPayload_ModuleRuntimeInstancesResponse;
class UStateTree;
class AGameModeBase;
class UVoxtaApiHandler;

/**
 * Holds the persistent StateTree that manages the Voxta integration.
 * Controls the high-level flow of the game by dictating the major gameplay states.
 *
 * Is persistent across the entire gameinstance.
 */
UCLASS()
class UVoxtaStateTreeSubsystem : public UGameInstanceSubsystem, public FTickableGameObject, public IVoxtaClient
{
	GENERATED_BODY()

public:
#pragma region UGameInstanceSubsystem
	virtual void Initialize(FSubsystemCollectionBase& collection) override;
	virtual void Deinitialize() override;
#pragma endregion

#pragma region FTickableGameObject
	virtual void Tick(float deltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override;
	virtual bool IsTickableInEditor() const override;
	virtual bool IsTickable() const override;
#pragma endregion

#pragma region IVoxtaClient
	virtual FOnVoxtaChatLoadingProgress& OnChatLoadingProgress() override;
	virtual FOnVoxtaChatStarted& OnChatStarted() override;
	virtual FOnVoxtaChatEnded& OnChatEnded() override;
	virtual FOnVoxtaCharactersLoaded& OnCharactersLoaded() override;
	virtual FOnVoxtaUserMessageReceived& OnUserMessageReceived() override;
	virtual FOnVoxtaReplyStarted& OnReplyStarted() override;
	virtual FOnVoxtaReplyChunkReceived& OnReplyChunkReceived() override;
	virtual FOnVoxtaReplyEnded& OnReplyEnded() override;
	virtual FOnVoxtaReplyCancelled& OnReplyCancelled() override;
	virtual void EnsureConnectionWithServer() override;
	virtual bool TrySendFlowEvent(FGameplayTag tag, bool hasPayload, const FConstStructView& payload) override;
	virtual bool AreServicesRunning() const override;
	virtual const TSet<VoxtaClientState>& GetStates() const override;
	virtual const FVoxtaUserConfiguration& GetUserConfiguration() const override;
	virtual const FString& GetUserName() const override;
	virtual TConstArrayView<FVoxtaCharacterData> GetAvailableCharacters() const override;
	virtual const FVoxtaCharacterData* TryGetCharacterById(const FString& charId) const override;
	virtual const FVoxtaActiveChatSession& GetActiveChatSession() const override;
	virtual const FString& GetActiveCharacterId() const override;
	virtual bool IsInOngoingConversation() const override;
	virtual const FVoxtaActiveReplyData& GetActiveReply() const override;
	virtual bool TryStartChat(const FString& characterId, const FString& contextText = FString()) override;
	virtual void StopChat() override;
	virtual bool TrySendUserTextMessage(const FString& messageText) override;
	virtual bool TryNotifySpeechPlaybackComplete(const FString& messageId) override;
#pragma endregion

	bool TryMarkNewStateActive(VoxtaClientState voxtaClientState);
	bool TryMarkStateInactive(VoxtaClientState voxtaClientState);

	void NotifyChatLoadingProgress(const FString& sessionId, const FText& text, float progress);
	void NotifyChatStarted(const FString& sessionId, const FString& chatId, const FString& chatCharacterId);
	void NotifyChatEnded();
	void NotifyUserMessageReceived(const FString& sessionId, const FString& senderId, const FString& text);
	void NotifyReplyStarted(const FString& messageId, const FString& senderId);
	void NotifyReplyChunkReceived(const FVoxtaReplyChunkData& chunkData);
	void NotifyReplyEnded(const FString& messageId);
	void NotifyReplyCancelled(const FString& messageId, const FString& reason);
	void NotifySpeechPlaybackCompleted(const FString& messageId);
	void SetRuntimeData(const FVoxtaRuntimeData& runtimeData);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voxta", meta=(RequiredAssetDataTags="Schema=UVoxtaStateTreeSchema"))
	TObjectPtr<UStateTree> m_stateTreeAsset;

private:
	void OnVoxtaConnected();
	void OnVoxtaConnectionError(const FString& error);
	void OnVoxtaDisconnected();
	void OnVoxtaServicesUpdated(const FVoxtaPayload_ModuleRuntimeInstancesResponse& response);
	void OnGameModePostLoginEvent(AGameModeBase* gameMode, APlayerController* newPlayer);

	void StartStateTree();
	void StopStateTree();
	bool SetContextRequirements(FStateTreeExecutionContext& context) const;
	bool CollectExternalData(
		const FStateTreeExecutionContext& context,
		const UStateTree* stateTree,
		TArrayView<const FStateTreeExternalDataDesc> externalDataDescs,
		TArrayView<FStateTreeDataView> outDataViews) const;

	UPROPERTY()
	FStateTreeInstanceData m_instanceData;
	UPROPERTY()
	FVoxtaUserConfiguration m_voxtaUserConfiguration;
	UPROPERTY()
	TObjectPtr<UVoxtaApiHandler> m_voxtaApiHandler;

	uint32 m_lastFrameNumberWeTicked = INDEX_NONE;
	bool m_isRunning = false;

	FOnVoxtaChatLoadingProgress m_chatLoadingProgressDelegate;
	FOnVoxtaChatStarted m_chatStartedDelegate;
	FOnVoxtaChatEnded m_chatEndedDelegate;
	FOnVoxtaCharactersLoaded m_charactersLoadedDelegate;
	FOnVoxtaUserMessageReceived m_userMessageReceivedDelegate;
	FOnVoxtaReplyStarted m_replyStartedDelegate;
	FOnVoxtaReplyChunkReceived m_replyChunkReceivedDelegate;
	FOnVoxtaReplyEnded m_replyEndedDelegate;
	FOnVoxtaReplyCancelled m_replyCancelledDelegate;

	TSet<VoxtaClientState> m_currentStates;
	FVoxtaRuntimeData m_runtimeData;
};
