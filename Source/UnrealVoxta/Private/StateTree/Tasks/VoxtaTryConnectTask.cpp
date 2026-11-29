// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "VoxtaTryConnectTask.h"
#include "StateTreeExecutionContext.h"
#include "VoxtaGlobals.h"
#include "Networking/VoxtaApiHandler.h"
#include "SubSystems/VoxtaStateTreeSubsystem.h"

const UScriptStruct* FVoxtaTryConnectTask::GetInstanceDataType() const
{
	return FInstanceDataType::StaticStruct();
}
EStateTreeRunStatus FVoxtaTryConnectTask::EnterState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const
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
		Super::ExitState(context, transitions);
		return EStateTreeRunStatus::Failed;
	}

	voxtaApiHandler->EstablishConnection(instanceData.m_VoxtaServerIpv4, instanceData.m_VoxtaServerPort);

	return EStateTreeRunStatus::Running;
}
