// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "VoxtaConversationTask.h"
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

	// TODO: also do these
	// FVoxtaPayload_ReplyStartResponse
	// FVoxtaPayload_ReplyChunkResponse
	// FVoxtaPayload_ReplyEndResponse
	// FVoxtaPayload_ReplyCancelledResponse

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
	}

	Super::ExitState(context, transitions);
}
