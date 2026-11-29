// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "VoxtaConversationUserTask.h"
#include "StateTreeAsyncExecutionContext.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "VoxtaGlobals.h"
#include "Networking/VoxtaApiHandler.h"
#include "Networking/VoxtaPayloads.h"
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
EStateTreeRunStatus FVoxtaConversationUserTask::Tick(FStateTreeExecutionContext& context, const float deltaTime) const
{
	const UVoxtaStateTreeSubsystem* subsystem = context.GetExternalDataPtr(m_VoxtaStateTreeSubsystemHandle);
	const UVoxtaApiHandler* voxtaApiHandler = context.GetExternalDataPtr(m_VoxtaApiHandlerHandle);

	if (!subsystem || !voxtaApiHandler)
	{
		return EStateTreeRunStatus::Running;
	}

	context.ForEachEvent([subsystem, voxtaApiHandler](const FStateTreeSharedEvent& sharedEvent)
	{
		if (!sharedEvent.IsValid() || sharedEvent->Tag != TAG_Voxta_Request_SendUserMessage)
		{
			return EStateTreeLoopEvents::Next;
		}

		if (const FVoxtaSendUserMessagePayload* payload = sharedEvent->Payload.GetPtr<FVoxtaSendUserMessagePayload>())
		{
			const FString& sessionId = subsystem->GetActiveChatSession().m_SessionId;
			if (!sessionId.IsEmpty() && !payload->m_MessageText.IsEmpty())
			{
				voxtaApiHandler->TrySendSendTextMessagePayload(sessionId, payload->m_MessageText);
			}
		}

		return EStateTreeLoopEvents::Consume;
	});

	return EStateTreeRunStatus::Running;
}
