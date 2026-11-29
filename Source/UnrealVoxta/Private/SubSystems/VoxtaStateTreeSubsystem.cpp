// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "SubSystems/VoxtaStateTreeSubsystem.h"
#include "IHubConnection.h"
#include "StateTree.h"
#include "VoxtaClientState.h"
#include "VoxtaGlobals.h"
#include "VoxtaPluginSettings.h"
#include "Networking/VoxtaApiHandler.h"
#include "Networking/VoxtaPayloads.h"
#include "StateTree/VoxtaStateTreeTags.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "StateTree/Tasks/VoxtaConversationCharacterTask.h"
#include "StateTree/Tasks/VoxtaTryConnectTask.h"
#include "StateTree/Tasks/VoxtaTryStartChatTask.h"

#pragma region UGameInstanceSubsystem
void UVoxtaStateTreeSubsystem::Initialize(FSubsystemCollectionBase& collection)
{
	Super::Initialize(collection);

	const UVoxtaPluginSettings* settings = GetDefault<UVoxtaPluginSettings>();
	if (settings && settings->m_stateTreeAsset.IsValid())
	{
		m_stateTreeAsset = Cast<UStateTree>(settings->m_stateTreeAsset.TryLoad());
	}

	m_voxtaApiHandler = NewObject<UVoxtaApiHandler>(this);
	m_voxtaApiHandler->Initialize();
	m_voxtaApiHandler->m_OnConnected.AddUObject(this, &UVoxtaStateTreeSubsystem::OnVoxtaConnected);
	m_voxtaApiHandler->m_OnConnectionError.AddUObject(this, &UVoxtaStateTreeSubsystem::OnVoxtaConnectionError);
	m_voxtaApiHandler->m_OnDisconnected.AddUObject(this, &UVoxtaStateTreeSubsystem::OnVoxtaDisconnected);
	m_voxtaApiHandler->OnResponse<FVoxtaPayload_ModuleRuntimeInstancesResponse>().AddUObject(this, &UVoxtaStateTreeSubsystem::OnVoxtaServicesUpdated);

	FGameModeEvents::GameModePostLoginEvent.AddUObject(this, &UVoxtaStateTreeSubsystem::OnGameModePostLoginEvent);
}
void UVoxtaStateTreeSubsystem::Deinitialize()
{
	FGameModeEvents::GameModePostLoginEvent.RemoveAll(this);

	if (m_voxtaApiHandler)
	{
		m_voxtaApiHandler->m_OnConnected.RemoveAll(this);
		m_voxtaApiHandler->m_OnConnectionError.RemoveAll(this);
		m_voxtaApiHandler->m_OnDisconnected.RemoveAll(this);
		m_voxtaApiHandler->OnResponse<FVoxtaPayload_ModuleRuntimeInstancesResponse>().RemoveAll(this);
	}

	StopStateTree();
	Super::Deinitialize();
}
#pragma endregion


#pragma region FTickableGameObject
void UVoxtaStateTreeSubsystem::Tick(const float deltaTime)
{
	if (m_lastFrameNumberWeTicked == GFrameCounter)
	{
		return;
	}
	m_lastFrameNumberWeTicked = GFrameCounter;

	const UWorld* world = GetWorld();
	if (!world || world->IsPreparingMapChange())
	{
		return;
	}

	if (m_isRunning && IsValid(m_stateTreeAsset))
	{
		FStateTreeExecutionContext context(*this, *m_stateTreeAsset, m_instanceData);
		if (SetContextRequirements(context))
		{
			context.Tick(deltaTime);
		}
	}
}
ETickableTickType UVoxtaStateTreeSubsystem::GetTickableTickType() const
{
	return ETickableTickType::Conditional;
}
TStatId UVoxtaStateTreeSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UVoxtaSubsystem, STATGROUP_Tickables);
}
bool UVoxtaStateTreeSubsystem::IsTickableWhenPaused() const
{
	return true;
}
bool UVoxtaStateTreeSubsystem::IsTickableInEditor() const
{
	return false;
}
bool UVoxtaStateTreeSubsystem::IsTickable() const
{
	return !HasAnyFlags(RF_ClassDefaultObject) && m_isRunning && IsValid(m_stateTreeAsset);
}
#pragma endregion


#pragma region IVoxtaClient
FOnVoxtaChatLoadingProgress& UVoxtaStateTreeSubsystem::OnChatLoadingProgress()
{
	return m_chatLoadingProgressDelegate;
}
FOnVoxtaChatStarted& UVoxtaStateTreeSubsystem::OnChatStarted()
{
	return m_chatStartedDelegate;
}
FOnVoxtaChatEnded& UVoxtaStateTreeSubsystem::OnChatEnded()
{
	return m_chatEndedDelegate;
}
FOnVoxtaCharactersLoaded& UVoxtaStateTreeSubsystem::OnCharactersLoaded()
{
	return m_charactersLoadedDelegate;
}
FOnVoxtaUserMessageReceived& UVoxtaStateTreeSubsystem::OnUserMessageReceived()
{
	return m_userMessageReceivedDelegate;
}
FOnVoxtaReplyStarted& UVoxtaStateTreeSubsystem::OnReplyStarted()
{
	return m_replyStartedDelegate;
}
FOnVoxtaReplyChunkReceived& UVoxtaStateTreeSubsystem::OnReplyChunkReceived()
{
	return m_replyChunkReceivedDelegate;
}
FOnVoxtaReplyEnded& UVoxtaStateTreeSubsystem::OnReplyEnded()
{
	return m_replyEndedDelegate;
}
FOnVoxtaReplyCancelled& UVoxtaStateTreeSubsystem::OnReplyCancelled()
{
	return m_replyCancelledDelegate;
}
void UVoxtaStateTreeSubsystem::EnsureConnectionWithServer()
{
	if (m_currentStates.Contains(VoxtaClientState::Authenticated))
	{
		return;
	}

	if (m_currentStates.Contains(VoxtaClientState::AttemptingToConnect) ||
		m_currentStates.Contains(VoxtaClientState::AttemptingToAuthenticate))
	{
		return; // TODO: not sure what to do with additional Ensure calls if the connection fails tbh
	}

	FVoxtaConnectPayload payload;
	payload.m_VoxtaServerIpv4 = m_voxtaUserConfiguration.m_VoxtaServerIpv4;
	payload.m_VoxtaServerPort = m_voxtaUserConfiguration.m_VoxtaServerPort;
	TrySendFlowEvent(TAG_Voxta_Request_Connection, true, FConstStructView::Make(payload));
}
bool UVoxtaStateTreeSubsystem::TrySendFlowEvent(const FGameplayTag tag, bool hasPayload, const FConstStructView& payload)
{
	const UWorld* world = GetWorld();

	ensureAlways(world);
	ensureAlways(!world->IsPreparingMapChange());
	ensureAlways(IsValid(m_stateTreeAsset));

	if (m_isRunning && world && !world->IsPreparingMapChange() && IsValid(m_stateTreeAsset))
	{
		UE_LOGFMT(LogVoxta, Log, "[{0}] Sending event {1}", StaticClass()->GetName(), tag.ToString());
		hasPayload
			? m_instanceData.GetMutableEventQueue().SendEvent(this, tag, payload)
			: m_instanceData.GetMutableEventQueue().SendEvent(this, tag);
		return true;
	}
	return false;
}
bool UVoxtaStateTreeSubsystem::AreServicesRunning() const
{
	return m_runtimeData.AreServicesRunning();
}
const TSet<VoxtaClientState>& UVoxtaStateTreeSubsystem::GetStates() const
{
	return m_currentStates;
}
const FVoxtaUserConfiguration& UVoxtaStateTreeSubsystem::GetUserConfiguration() const
{
	return m_voxtaUserConfiguration;
}
const FString& UVoxtaStateTreeSubsystem::GetUserName() const
{
	return m_runtimeData.m_User.m_Name;
}
TConstArrayView<FVoxtaCharacterData> UVoxtaStateTreeSubsystem::GetAvailableCharacters() const
{
	return m_runtimeData.m_Characters;
}
const FVoxtaCharacterData* UVoxtaStateTreeSubsystem::TryGetCharacterById(const FString& charId) const
{
	return m_runtimeData.m_Characters.FindByPredicate([&charId](const FVoxtaCharacterData& charData)
	{
		return charData.m_Id.Equals(charId, ESearchCase::IgnoreCase);
	});
}
const FVoxtaActiveChatSession& UVoxtaStateTreeSubsystem::GetActiveChatSession() const
{
	return m_runtimeData.m_ActiveChatSession;
}
const FString& UVoxtaStateTreeSubsystem::GetActiveCharacterId() const
{
	return m_runtimeData.m_ActiveChatSession.m_CharacterId;
}
bool UVoxtaStateTreeSubsystem::IsInOngoingConversation() const
{
	return m_runtimeData.m_ActiveChatSession.IsValid();
}
const FVoxtaActiveReplyData& UVoxtaStateTreeSubsystem::GetActiveReply() const
{
	return m_runtimeData.m_ActiveReply;
}
bool UVoxtaStateTreeSubsystem::TryStartChat(const FString& characterId, const FString& contextText)
{
	if (characterId.IsEmpty())
	{
		UE_LOGFMT(LogVoxta, Warning, "[{0}] Cannot start chat: characterId is empty.", StaticClass()->GetName());
		return false;
	}

	if (!m_currentStates.Contains(VoxtaClientState::Authenticated))
	{
		UE_LOGFMT(LogVoxta, Warning, "[{0}] Cannot start chat: client is not authenticated.", StaticClass()->GetName());
		return false;
	}

	if (IsInOngoingConversation() || m_currentStates.Contains(VoxtaClientState::AttemptingToStartChat))
	{
		UE_LOGFMT(LogVoxta, Warning, "[{0}] Cannot start chat: conversation already active or starting.", StaticClass()->GetName());
		return false;
	}

	FVoxtaTryStartChatPayload payload;
	payload.m_ChatCharacter = characterId;

	return TrySendFlowEvent(TAG_Voxta_Request_StartChat, true, FConstStructView::Make(payload));
}
void UVoxtaStateTreeSubsystem::StopChat()
{
	if (!IsInOngoingConversation())
	{
		UE_LOGFMT(LogVoxta, Log, "[{0}] StopChat ignored: no active conversation session.", StaticClass()->GetName());
		return;
	}

	TrySendFlowEvent(TAG_Voxta_Request_StopChat, false, FConstStructView());
}
bool UVoxtaStateTreeSubsystem::TrySendUserTextMessage(const FString& messageText)
{
	if (messageText.IsEmpty())
	{
		return false;
	}

	if (!IsInOngoingConversation())
	{
		UE_LOGFMT(LogVoxta, Warning, "[{0}] Cannot send text message: no active conversation session.", StaticClass()->GetName());
		return false;
	}

	FVoxtaSendUserMessagePayload payload;
	payload.m_MessageText = messageText;
	return TrySendFlowEvent(TAG_Voxta_Request_SendUserMessage, true, FConstStructView::Make(payload));
}
bool UVoxtaStateTreeSubsystem::TryNotifySpeechPlaybackComplete(const FString& messageId)
{
	if (messageId.IsEmpty())
	{
		return false;
	}

	if (!IsInOngoingConversation())
	{
		UE_LOGFMT(LogVoxta, Warning, "[{0}] Cannot complete playback: no active conversation session.", StaticClass()->GetName());
		return false;
	}

	if (!m_runtimeData.m_ActiveReply.m_MessageId.Equals(messageId, ESearchCase::IgnoreCase))
	{
		UE_LOGFMT(LogVoxta, Warning, "[{0}] Ignoring playback complete for {1}; active reply is {2}.",
			StaticClass()->GetName(),
			messageId,
			m_runtimeData.m_ActiveReply.m_MessageId);
		return false;
	}

	FVoxtaCompletePlaybackPayload payload;
	payload.m_MessageId = messageId;
	return TrySendFlowEvent(TAG_Voxta_Request_MarkPlaybackCompleted, true, FConstStructView::Make(payload));
}
#pragma endregion


bool UVoxtaStateTreeSubsystem::TryMarkNewStateActive(VoxtaClientState voxtaClientState)
{
	UE_LOGFMT(LogVoxta, Log, "[{0}] TryMarkNewStateActive: {1}", StaticClass()->GetName(), UEnum::GetValueAsString(voxtaClientState));
	bool alreadyActive = false;
	m_currentStates.Emplace(voxtaClientState, &alreadyActive);
	return !alreadyActive;
}
bool UVoxtaStateTreeSubsystem::TryMarkStateInactive(VoxtaClientState voxtaClientState)
{
	UE_LOGFMT(LogVoxta, Log, "[{0}] TryMarkStateInactive: {1}", StaticClass()->GetName(), UEnum::GetValueAsString(voxtaClientState));
	return m_currentStates.Remove(voxtaClientState) > 0;
}
void UVoxtaStateTreeSubsystem::NotifyChatLoadingProgress(const FString& sessionId, const FText& text, float progress)
{
	// TODO: validate the session to the current chat
	m_chatLoadingProgressDelegate.Broadcast(text, progress);
}
void UVoxtaStateTreeSubsystem::NotifyChatStarted(const FString& sessionId, const FString& chatId, const FString& chatCharacterId)
{
	m_runtimeData.m_ActiveChatSession.m_SessionId = sessionId;
	m_runtimeData.m_ActiveChatSession.m_ChatId = chatId;
	m_runtimeData.m_ActiveChatSession.m_CharacterId = chatCharacterId;

	m_chatStartedDelegate.Broadcast(chatId);
	TrySendFlowEvent(TAG_Voxta_Notify_StartedChat, false, FConstStructView());
}
void UVoxtaStateTreeSubsystem::NotifyChatEnded()
{
	m_runtimeData.m_ActiveChatSession.Reset();
	m_chatEndedDelegate.Broadcast();
	TrySendFlowEvent(TAG_Voxta_Notify_EndedChat, false, FConstStructView());
}
void UVoxtaStateTreeSubsystem::NotifyUserMessageReceived(const FString& sessionId, const FString& senderId, const FString& text)
{
	ensureAlways(!m_runtimeData.m_User.m_Id.IsEmpty());
	const bool isUserSender = senderId.Equals(m_runtimeData.m_User.m_Id, ESearchCase::IgnoreCase);

	if (!isUserSender)
	{
		UE_LOGFMT(LogVoxta, Error, "[{0}] Received user message but senderId {1} did not match userId? {2}.",
			StaticClass()->GetName(),
			senderId,
			m_runtimeData.m_User.m_Id);
		return;
	}

	m_userMessageReceivedDelegate.Broadcast(FText::FromString(text));
}
void UVoxtaStateTreeSubsystem::NotifyReplyStarted(const FString& messageId, const FString& senderId)
{
	m_runtimeData.m_ActiveReply.Reset();
	m_runtimeData.m_ActiveReply.m_MessageId = messageId;
	m_runtimeData.m_ActiveReply.m_SenderId = senderId;

	m_replyStartedDelegate.Broadcast(messageId, senderId);
	TrySendFlowEvent(TAG_Voxta_Notify_ReplyStarted, false, FConstStructView());
}
void UVoxtaStateTreeSubsystem::NotifyReplyChunkReceived(const FVoxtaReplyChunkData& chunkData)
{
	m_runtimeData.m_ActiveReply.m_AccumulatedText += chunkData.m_Text;
	m_runtimeData.m_ActiveReply.m_Chunks.Add(chunkData);

	m_replyChunkReceivedDelegate.Broadcast(chunkData);
}
void UVoxtaStateTreeSubsystem::NotifyReplyEnded(const FString& messageId)
{
	if (m_runtimeData.m_ActiveReply.m_MessageId.Equals(messageId, ESearchCase::IgnoreCase))
	{
		m_runtimeData.m_ActiveReply.m_HasReplyEnded = true;
	}
	m_replyEndedDelegate.Broadcast(messageId);
	TrySendFlowEvent(TAG_Voxta_Notify_ReplyEnded, false, FConstStructView());
}
void UVoxtaStateTreeSubsystem::NotifyReplyCancelled(const FString& messageId, const FString& reason)
{
	m_runtimeData.m_ActiveReply.Reset();

	m_replyCancelledDelegate.Broadcast(messageId, reason);
	TrySendFlowEvent(TAG_Voxta_Notify_ReplyCancelled, false, FConstStructView());
}
void UVoxtaStateTreeSubsystem::NotifySpeechPlaybackCompleted(const FString& messageId)
{
	if (m_runtimeData.m_ActiveReply.m_MessageId.Equals(messageId, ESearchCase::IgnoreCase))
	{
		m_runtimeData.m_ActiveReply.Reset();
	}
	TrySendFlowEvent(TAG_Voxta_Notify_PlaybackCompleted, false, FConstStructView());
}
void UVoxtaStateTreeSubsystem::SetRuntimeData(const FVoxtaRuntimeData& runtimeData)
{
	m_runtimeData = runtimeData;
	OnCharactersLoaded().Broadcast(m_runtimeData.m_Characters);
}
void UVoxtaStateTreeSubsystem::OnVoxtaConnected()
{
	UE_LOGFMT(LogVoxta, Log, "[{0}] Voxta Connected.", StaticClass()->GetName());
	TrySendFlowEvent(TAG_Voxta_Notify_SocketConnected, false, FConstStructView());
}
void UVoxtaStateTreeSubsystem::OnVoxtaConnectionError(const FString& error)
{
	UE_LOGFMT(LogVoxta, Error, "[{0}] Voxta Connection Error {1}", StaticClass()->GetName(), error);
	// TODO: handle this in the statetree
}
void UVoxtaStateTreeSubsystem::OnVoxtaDisconnected()
{
	UE_LOGFMT(LogVoxta, Warning, "[{0}] Voxta Socket Disconnected.", StaticClass()->GetName());
	// TODO: handle this in the statetree
}
void UVoxtaStateTreeSubsystem::OnVoxtaServicesUpdated(const FVoxtaPayload_ModuleRuntimeInstancesResponse& response)
{
	m_runtimeData.m_Services.Empty();

	for (const FVoxtaPayload_ModuleRuntimeInstancesResponse_Instance& instance : response.instances)
	{
		FVoxtaServiceStatus serviceStatus;
		serviceStatus.m_Name = instance.name;
		serviceStatus.m_RuntimeInstanceId = instance.id;
		serviceStatus.m_Status = instance.status;
		serviceStatus.m_IsRunning = instance.status.Equals(TEXT("Running"), ESearchCase::IgnoreCase);
		m_runtimeData.m_Services.Add(MoveTemp(serviceStatus));

		UE_LOGFMT(LogVoxta, Log, "[{0}] Service '{1}' status updated to '{2}'", StaticClass()->GetName(), instance.name, instance.status);
	}
}
void UVoxtaStateTreeSubsystem::OnGameModePostLoginEvent(AGameModeBase* gameMode, APlayerController* newPlayer)
{
	StartStateTree();
}
void UVoxtaStateTreeSubsystem::StartStateTree()
{
	if (m_isRunning || !IsValid(m_stateTreeAsset))
	{
		return;
	}

	FStateTreeExecutionContext context(*this, *m_stateTreeAsset, m_instanceData);
	if (SetContextRequirements(context))
	{
		if (context.Start() == EStateTreeRunStatus::Running)
		{
			m_isRunning = true;
			UE_LOGFMT(LogVoxta, Log, "[{0}] Voxta StateTree started.", StaticClass()->GetName());
		}
	}
}
void UVoxtaStateTreeSubsystem::StopStateTree()
{
	if (!m_isRunning || !IsValid(m_stateTreeAsset))
	{
		return;
	}

	FStateTreeExecutionContext context(*this, *m_stateTreeAsset, m_instanceData);
	if (SetContextRequirements(context))
	{
		context.Stop();
	}
	m_isRunning = false;
	UE_LOGFMT(LogVoxta, Log, "[{0}] Voxta StateTree stopped.", StaticClass()->GetName());
}
bool UVoxtaStateTreeSubsystem::SetContextRequirements(FStateTreeExecutionContext& context) const
{
	if (!context.IsValid() || !m_stateTreeAsset)
	{
		return false;
	}

	context.SetContextDataByName(
		UVoxtaStateTreeSchema::VOXTA_API_HANDLER_NAME,
		FStateTreeDataView(UVoxtaApiHandler::StaticClass(), m_voxtaApiHandler)
	);

	context.SetContextDataByName(
		UVoxtaStateTreeSchema::VOXTA_STATE_TREE_SUBSYSTEM_NAME,
		FStateTreeDataView(StaticClass(), const_cast<UVoxtaStateTreeSubsystem*>(this))
	);

	context.SetCollectExternalDataCallback(
		FOnCollectStateTreeExternalData::CreateUObject(this, &UVoxtaStateTreeSubsystem::CollectExternalData)
	);

	return context.AreContextDataViewsValid();
}
bool UVoxtaStateTreeSubsystem::CollectExternalData(
	const FStateTreeExecutionContext& context,
	const UStateTree* stateTree,
	TArrayView<const FStateTreeExternalDataDesc> externalDataDescs,
	TArrayView<FStateTreeDataView> outDataViews) const
{
	for (int32 i = 0; i < externalDataDescs.Num(); ++i)
	{
		const FStateTreeExternalDataDesc& desc = externalDataDescs[i];

		if (desc.Struct == UVoxtaApiHandler::StaticClass())
		{
			outDataViews[i] = FStateTreeDataView(UVoxtaApiHandler::StaticClass(), m_voxtaApiHandler);
		}
		else if (desc.Struct == StaticClass())
		{
			outDataViews[i] = FStateTreeDataView(StaticClass(), const_cast<UVoxtaStateTreeSubsystem*>(this));
		}
	}
	return true;
}
