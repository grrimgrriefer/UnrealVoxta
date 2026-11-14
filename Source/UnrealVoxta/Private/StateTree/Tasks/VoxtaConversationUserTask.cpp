// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "VoxtaConversationUserTask.h"
#include "StateTreeAsyncExecutionContext.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "VoxtaGlobals.h"
#include "RawAPI/VoxtaApiHandler.h"
#include "RawAPI/VoxtaPayloads.h"
#include "StateTree/VoxtaStateTreeTags.h"
#include "SubSystems/VoxtaStateTreeSubsystem.h"

const UScriptStruct* FVoxtaConversationUserTask::GetInstanceDataType() const
{
	return FInstanceDataType::StaticStruct();
}
EStateTreeRunStatus FVoxtaConversationUserTask::EnterState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const
{
	FInstanceDataType& instanceData = context.GetInstanceData(*this);
	UVoxtaApiHandler* voxtaApiHandler = context.GetExternalDataPtr(m_VoxtaApiHandlerHandle);
	ensureAlways(voxtaApiHandler);

	if (!voxtaApiHandler)
	{
		UE_LOGFMT(LogVoxta, Error, "[{0}] Failed to resolve UVoxtaApiHandler.", StaticStruct()->GetName());
		return EStateTreeRunStatus::Failed;
	}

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

	return EStateTreeRunStatus::Running;
}
void FVoxtaConversationUserTask::ExitState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const
{
	FInstanceDataType& instanceData = context.GetInstanceData(*this);
	UVoxtaApiHandler* voxtaApiHandler = context.GetExternalDataPtr(m_VoxtaApiHandlerHandle);

	if (voxtaApiHandler && instanceData.m_ChatUpdateDelegateHandle.IsValid())
	{
		voxtaApiHandler->OnResponse<FVoxtaPayload_ChatUpdateResponse>().Remove(instanceData.m_ChatUpdateDelegateHandle);
		instanceData.m_ChatUpdateDelegateHandle.Reset();
	}
}
