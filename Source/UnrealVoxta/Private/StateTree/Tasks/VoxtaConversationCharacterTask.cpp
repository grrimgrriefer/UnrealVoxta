// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "VoxtaConversationCharacterTask.h"
#include "StateTreeAsyncExecutionContext.h"
#include "StateTreeEvents.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "VoxtaGlobals.h"
#include "VoxtaRuntimeData.h"
#include "RawAPI/VoxtaApiHandler.h"
#include "RawAPI/VoxtaPayloads.h"
#include "StateTree/VoxtaStateTreeTags.h"
#include "SubSystems/VoxtaStateTreeSubsystem.h"

const UScriptStruct* FVoxtaConversationCharacterTask::GetInstanceDataType() const
{
	return FInstanceDataType::StaticStruct();
}
EStateTreeRunStatus FVoxtaConversationCharacterTask::EnterState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const
{
	FInstanceDataType& instanceData = context.GetInstanceData(*this);
	UVoxtaApiHandler* voxtaApiHandler = context.GetExternalDataPtr(m_VoxtaApiHandlerHandle);
	ensureAlways(voxtaApiHandler);

	if (!voxtaApiHandler)
	{
		UE_LOGFMT(LogVoxta, Error, "[{0}] Failed to resolve UVoxtaApiHandler.", StaticStruct()->GetName());
		return EStateTreeRunStatus::Failed;
	}

	instanceData.m_PendingPlaybackCompleteMessageId.Empty();

	instanceData.m_ReplyStartDelegateHandle = voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyStartResponse>().AddLambda(
		[weakContext = context.MakeWeakExecutionContext()](const FVoxtaPayload_ReplyStartResponse& response)
		{
			const FStateTreeStrongExecutionContext strongContext = weakContext.MakeStrongExecutionContext();
			if (!strongContext.IsValid())
			{
				return;
			}

			if (UVoxtaStateTreeSubsystem* subsystem = Cast<UVoxtaStateTreeSubsystem>(strongContext.GetOwner().Get()))
			{
				UE_LOGFMT(LogVoxta, Verbose, "[{0}] Reply start received for message {1} from {2}.",
					StaticStruct()->GetName(),
					response.messageId,
					response.senderId);

				subsystem->NotifyReplyStarted(response.messageId, response.senderId);
			}
		});

	instanceData.m_ReplyChunkDelegateHandle = voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyChunkResponse>().AddLambda(
		[weakContext = context.MakeWeakExecutionContext()](const FVoxtaPayload_ReplyChunkResponse& response)
		{
			const FStateTreeStrongExecutionContext strongContext = weakContext.MakeStrongExecutionContext();
			if (!strongContext.IsValid())
			{
				return;
			}

			if (UVoxtaStateTreeSubsystem* subsystem = Cast<UVoxtaStateTreeSubsystem>(strongContext.GetOwner().Get()))
			{
				UE_LOGFMT(LogVoxta, Verbose, "[{0}] Reply chunk [{1}..{2}] for message {3}: \"{4}\" (Audio: {5})",
					StaticStruct()->GetName(),
					response.startIndex,
					response.endIndex,
					response.messageId,
					response.text,
					response.audioUrl);

				FVoxtaReplyChunkData chunkData;
				chunkData.m_MessageId = response.messageId;
				chunkData.m_SenderId = response.senderId;
				chunkData.m_StartIndex = response.startIndex;
				chunkData.m_EndIndex = response.endIndex;
				chunkData.m_Text = response.text;
				chunkData.m_AudioUrl = response.audioUrl;
				chunkData.m_IsNarration = response.isNarration;

				subsystem->NotifyReplyChunkReceived(chunkData);
			}
		});

	instanceData.m_ReplyEndDelegateHandle = voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyEndResponse>().AddLambda(
		[weakContext = context.MakeWeakExecutionContext()](const FVoxtaPayload_ReplyEndResponse& response)
		{
			const FStateTreeStrongExecutionContext strongContext = weakContext.MakeStrongExecutionContext();
			if (!strongContext.IsValid())
			{
				return;
			}

			if (UVoxtaStateTreeSubsystem* subsystem = Cast<UVoxtaStateTreeSubsystem>(strongContext.GetOwner().Get()))
			{
				UE_LOGFMT(LogVoxta, Verbose, "[{0}] Reply end received for message {1}.",
					StaticStruct()->GetName(),
					response.messageId);
				subsystem->NotifyReplyEnded(response.messageId);
			}
		});

	instanceData.m_ReplyCancelledDelegateHandle = voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyCancelledResponse>().AddLambda(
		[weakContext = context.MakeWeakExecutionContext()](const FVoxtaPayload_ReplyCancelledResponse& response)
		{
			const FStateTreeStrongExecutionContext strongContext = weakContext.MakeStrongExecutionContext();
			if (!strongContext.IsValid())
			{
				return;
			}

			if (UVoxtaStateTreeSubsystem* subsystem = Cast<UVoxtaStateTreeSubsystem>(strongContext.GetOwner().Get()))
			{
				UE_LOGFMT(LogVoxta, Warning, "[{0}] Reply cancelled for message {1}. Reason: {2}",
					StaticStruct()->GetName(),
					response.messageId,
					response.reason);
				subsystem->NotifyReplyCancelled(response.messageId, response.reason);
			}
		});

	instanceData.m_SpeechPlaybackCompleteDelegateHandle =
		voxtaApiHandler->OnResponse<FVoxtaPayload_SpeechPlaybackCompleteResponse>().AddLambda(
			[weakContext = context.MakeWeakExecutionContext()](
				const FVoxtaPayload_SpeechPlaybackCompleteResponse& response)
			{
				const FStateTreeStrongExecutionContext strongContext = weakContext.MakeStrongExecutionContext();
				if (!strongContext.IsValid())
				{
					return;
				}

				if (UVoxtaStateTreeSubsystem* subsystem = Cast<UVoxtaStateTreeSubsystem>(strongContext.GetOwner().Get()))
				{
					if (!subsystem->GetActiveChatSession().m_SessionId.Equals(response.sessionId, ESearchCase::IgnoreCase))
					{
						UE_LOGFMT(LogVoxta, Warning, "[{0}] Ignoring speechPlaybackComplete echo for session {1}; active session is {2}.",
							StaticStruct()->GetName(),
							response.sessionId,
							subsystem->GetActiveChatSession().m_SessionId);
						return;
					}

					UE_LOGFMT(LogVoxta, Verbose, "[{0}] Speech playback complete echo received for message {1}.",
						StaticStruct()->GetName(),
						response.messageId);
					subsystem->NotifySpeechPlaybackCompleted(response.messageId);
				}
			});

	return EStateTreeRunStatus::Running;
}
void FVoxtaConversationCharacterTask::ExitState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const
{
	FInstanceDataType& instanceData = context.GetInstanceData(*this);
	UVoxtaApiHandler* voxtaApiHandler = context.GetExternalDataPtr(m_VoxtaApiHandlerHandle);

	instanceData.m_PendingPlaybackCompleteMessageId.Empty();

	if (voxtaApiHandler)
	{
		if (instanceData.m_ReplyStartDelegateHandle.IsValid())
		{
			voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyStartResponse>().Remove(instanceData.m_ReplyStartDelegateHandle);
			instanceData.m_ReplyStartDelegateHandle.Reset();
		}
		if (instanceData.m_ReplyChunkDelegateHandle.IsValid())
		{
			voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyChunkResponse>().Remove(instanceData.m_ReplyChunkDelegateHandle);
			instanceData.m_ReplyChunkDelegateHandle.Reset();
		}
		if (instanceData.m_ReplyEndDelegateHandle.IsValid())
		{
			voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyEndResponse>().Remove(instanceData.m_ReplyEndDelegateHandle);
			instanceData.m_ReplyEndDelegateHandle.Reset();
		}
		if (instanceData.m_ReplyCancelledDelegateHandle.IsValid())
		{
			voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyCancelledResponse>().Remove(
				instanceData.m_ReplyCancelledDelegateHandle
			);
			instanceData.m_ReplyCancelledDelegateHandle.Reset();
		}
		if (instanceData.m_SpeechPlaybackCompleteDelegateHandle.IsValid())
		{
			voxtaApiHandler->OnResponse<FVoxtaPayload_SpeechPlaybackCompleteResponse>().Remove(
				instanceData.m_SpeechPlaybackCompleteDelegateHandle
			);
			instanceData.m_SpeechPlaybackCompleteDelegateHandle.Reset();
		}
	}
}
EStateTreeRunStatus FVoxtaConversationCharacterTask::Tick(FStateTreeExecutionContext& context, const float deltaTime) const
{
	const UVoxtaStateTreeSubsystem* subsystem = context.GetExternalDataPtr(m_VoxtaStateTreeSubsystemHandle);
	const UVoxtaApiHandler* voxtaApiHandler = context.GetExternalDataPtr(m_VoxtaApiHandlerHandle);

	if (!subsystem || !voxtaApiHandler)
	{
		return EStateTreeRunStatus::Running;
	}

	FInstanceDataType& instanceData = context.GetInstanceData(*this);

	context.ForEachEvent([&instanceData](const FStateTreeSharedEvent& sharedEvent)
	{
		if (!sharedEvent.IsValid() || sharedEvent->Tag != TAG_Voxta_Request_MarkPlaybackCompleted)
		{
			return EStateTreeLoopEvents::Next;
		}

		if (const FVoxtaCompletePlaybackPayload* payload = sharedEvent->Payload.GetPtr<FVoxtaCompletePlaybackPayload>())
		{
			instanceData.m_PendingPlaybackCompleteMessageId = payload->m_MessageId;
		}

		return EStateTreeLoopEvents::Consume;
	});

	if (!instanceData.m_PendingPlaybackCompleteMessageId.IsEmpty())
	{
		const FVoxtaActiveReplyData& activeReply = subsystem->GetActiveReply();
		if (!activeReply.IsValid() ||
			!activeReply.m_MessageId.Equals(instanceData.m_PendingPlaybackCompleteMessageId, ESearchCase::IgnoreCase))
		{
			instanceData.m_PendingPlaybackCompleteMessageId.Empty();
		}
		else if (activeReply.m_HasReplyEnded)
		{
			const FString& sessionId = subsystem->GetActiveChatSession().m_SessionId;
			if (!sessionId.IsEmpty())
			{
				voxtaApiHandler->TrySendSpeechPlaybackCompletePayload(
					sessionId,
					instanceData.m_PendingPlaybackCompleteMessageId
				);
			}
			instanceData.m_PendingPlaybackCompleteMessageId.Empty();
		}
	}

	return EStateTreeRunStatus::Running;
}
