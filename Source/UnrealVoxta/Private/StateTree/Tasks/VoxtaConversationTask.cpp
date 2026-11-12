// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "VoxtaConversationTask.h"
#include "StateTreeAsyncExecutionContext.h"
#include "StateTreeExecutionContext.h"
#include "VoxtaGlobals.h"
#include "RawAPI/VoxtaApiHandler.h"
#include "RawAPI/VoxtaPayloads.h"
#include "SubSystems/VoxtaStateTreeSubsystem.h"

const UStruct* FVoxtaConversationTask::GetInstanceDataType() const
{
	return FInstanceDataType::StaticStruct();
}
EStateTreeRunStatus FVoxtaConversationTask::EnterState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const
{
	if (Super::EnterState(context, transitions) == EStateTreeRunStatus::Failed)
	{
		return EStateTreeRunStatus::Failed;
	}

	FInstanceDataType& instanceData = context.GetInstanceData(*this);
	UVoxtaApiHandler* voxtaApiHandler = context.GetExternalDataPtr(m_VoxtaApiHandlerHandle);
	ensureAlways(voxtaApiHandler);

	if (!voxtaApiHandler)
	{
		UE_LOGFMT(LogVoxta, Error, "[{0}] Failed to resolve UVoxtaApiHandler.", StaticStruct()->GetName());
		return EStateTreeRunStatus::Failed;
	}

	instanceData.m_ChatEndedDelegateHandle = voxtaApiHandler->OnResponse<FVoxtaPayload_ChatClosedResponse>().AddLambda(
		[weakContext = context.MakeWeakExecutionContext()](const FVoxtaPayload_ChatClosedResponse& response)
		{
			const FStateTreeStrongExecutionContext strongContext = weakContext.MakeStrongExecutionContext();
			if (!strongContext.IsValid())
			{
				return;
			}

			if (UVoxtaStateTreeSubsystem* subsystem = Cast<UVoxtaStateTreeSubsystem>(strongContext.GetOwner().Get()))
			{
				subsystem->NotifyChatEnded();
			}
		});

	instanceData.m_ChatUpdateDelegateHandle = voxtaApiHandler->OnResponse<FVoxtaPayload_ChatUpdateResponse>().AddLambda(
		[weakContext = context.MakeWeakExecutionContext()](const FVoxtaPayload_ChatUpdateResponse& response)
		{
			const FStateTreeStrongExecutionContext strongContext = weakContext.MakeStrongExecutionContext();
			if (!strongContext.IsValid())
			{
				return;
			}

			if (UVoxtaStateTreeSubsystem* subsystem = Cast<UVoxtaStateTreeSubsystem>(strongContext.GetOwner().Get()))
			{
				subsystem->NotifyUserMessageReceived(
					response.sessionId,
					response.senderId,
					response.text
				);
			}
		});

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
				UE_LOGFMT(LogVoxta, Verbose, "[{0}] Reply end received for message {1}.", StaticStruct()->GetName(), response.messageId);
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

	return EStateTreeRunStatus::Running;
}
void FVoxtaConversationTask::ExitState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const
{
	FInstanceDataType& instanceData = context.GetInstanceData(*this);
	UVoxtaApiHandler* voxtaApiHandler = context.GetExternalDataPtr(m_VoxtaApiHandlerHandle);

	if (voxtaApiHandler)
	{
		if (instanceData.m_ChatEndedDelegateHandle.IsValid())
		{
			voxtaApiHandler->OnResponse<FVoxtaPayload_ChatClosedResponse>().Remove(
				instanceData.m_ChatEndedDelegateHandle
			);
			instanceData.m_ChatEndedDelegateHandle.Reset();
		}
		if (instanceData.m_ChatUpdateDelegateHandle.IsValid())
		{
			voxtaApiHandler->OnResponse<FVoxtaPayload_ChatUpdateResponse>().Remove(
				instanceData.m_ChatUpdateDelegateHandle
			);
			instanceData.m_ChatUpdateDelegateHandle.Reset();
		}
		if (instanceData.m_ReplyStartDelegateHandle.IsValid())
		{
			voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyStartResponse>().Remove(
				instanceData.m_ReplyStartDelegateHandle
			);
			instanceData.m_ReplyStartDelegateHandle.Reset();
		}
		if (instanceData.m_ReplyChunkDelegateHandle.IsValid())
		{
			voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyChunkResponse>().Remove(
				instanceData.m_ReplyChunkDelegateHandle
			);
			instanceData.m_ReplyChunkDelegateHandle.Reset();
		}
		if (instanceData.m_ReplyEndDelegateHandle.IsValid())
		{
			voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyEndResponse>().Remove(
				instanceData.m_ReplyEndDelegateHandle
			);
			instanceData.m_ReplyEndDelegateHandle.Reset();
		}
		if (instanceData.m_ReplyCancelledDelegateHandle.IsValid())
		{
			voxtaApiHandler->OnResponse<FVoxtaPayload_ReplyCancelledResponse>().Remove(
				instanceData.m_ReplyCancelledDelegateHandle
			);
			instanceData.m_ReplyCancelledDelegateHandle.Reset();
		}
	}

	Super::ExitState(context, transitions);
}
