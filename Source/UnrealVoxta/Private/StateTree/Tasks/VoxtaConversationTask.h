// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "VoxtaBaseTask.h"
#include "VoxtaClientState.h"
#include "VoxtaConversationTask.generated.h"

USTRUCT()
struct UNREALVOXTA_API FVoxtaConversationTaskInstanceData
{
	GENERATED_BODY()

	FDelegateHandle m_ChatEndedDelegateHandle;
};

/**
 * Handles overall chat session lifecycle (start/end) via the VoxtaApiHandler.
 */
USTRUCT(meta = (DisplayName = "Voxta handling active conversation", Category = "Voxta"))
struct UNREALVOXTA_API FVoxtaConversationTask : public FVoxtaBaseTask
{
	GENERATED_BODY()

public:
	using FInstanceDataType = FVoxtaConversationTaskInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const override;
	virtual void ExitState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const override;

protected:
	virtual VoxtaClientState GetStateForTask(FStateTreeExecutionContext& context) const override { return VoxtaClientState::InConversation; }
};
