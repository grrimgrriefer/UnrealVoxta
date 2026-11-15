// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "VoxtaBaseTask.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "VoxtaClientState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "SubSystems/VoxtaStateTreeSubsystem.h"
#include "VoxtaGlobals.h"

FVoxtaBaseTask::FVoxtaBaseTask()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = true;
}
bool FVoxtaBaseTask::Link(FStateTreeLinker& linker)
{
	linker.LinkExternalData(m_VoxtaStateTreeSubsystemHandle);
	linker.LinkExternalData(m_VoxtaApiHandlerHandle);

	ensureAlways(m_VoxtaStateTreeSubsystemHandle.IsValid());
	ensureAlways(m_VoxtaApiHandlerHandle.IsValid());
	return true;
}
EStateTreeRunStatus FVoxtaBaseTask::EnterState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const
{
	UE_LOGFMT(LogVoxta, Verbose, "[{0}] ++ Entered state {1}.", StaticStruct()->GetName(), UEnum::GetValueAsString(GetStateForTask(context)));

	UVoxtaStateTreeSubsystem* subsystem = context.GetExternalDataPtr(m_VoxtaStateTreeSubsystemHandle);
	ensureAlways(subsystem);
	return IsValid(subsystem) && subsystem->TryMarkNewStateActive(GetStateForTask(context))
		? EStateTreeRunStatus::Running
		: EStateTreeRunStatus::Failed;
}
void FVoxtaBaseTask::ExitState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const
{
	UVoxtaStateTreeSubsystem* subsystem = context.GetExternalDataPtr(m_VoxtaStateTreeSubsystemHandle);
	ensureAlways(subsystem);
	if (IsValid(subsystem))
	{
		subsystem->TryMarkStateInactive(GetStateForTask(context));
	}
	UE_LOGFMT(LogVoxta, Verbose, "[{0}] -- Exited state {1}.", StaticStruct()->GetName(), UEnum::GetValueAsString(GetStateForTask(context)));
}
EStateTreeRunStatus FVoxtaBaseTask::Tick(FStateTreeExecutionContext& context, const float deltaTime) const
{
	return EStateTreeRunStatus::Running;
}
VoxtaClientState FVoxtaBaseTask::GetStateForTask(FStateTreeExecutionContext& context) const
{
	return VoxtaClientState::Invalid;
}
