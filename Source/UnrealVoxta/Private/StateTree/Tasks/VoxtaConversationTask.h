// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "VoxtaBaseTask.h"
#include "VoxtaClientState.h"
#include "VoxtaConversationTask.generated.h"

class UVoxtaApiHandler;

USTRUCT()
struct UNREALVOXTA_API FVoxtaConversationTaskInstanceData
{
	GENERATED_BODY()

	FDelegateHandle m_ChatEndedDelegateHandle;
	FDelegateHandle m_ChatUpdateDelegateHandle;
	FDelegateHandle m_ReplyStartDelegateHandle;
	FDelegateHandle m_ReplyChunkDelegateHandle;
	FDelegateHandle m_ReplyEndDelegateHandle;
	FDelegateHandle m_ReplyCancelledDelegateHandle;
};

/**
 * Takes care of sending and receiving chat-related messages via the VoxtaApiHandler.
 * Actively dictates which substate should be active, but does not 'do' anything with any UObjects itself.
 */
USTRUCT(meta = (DisplayName = "Voxta handling active conversation", Category = "Voxta"))
struct UNREALVOXTA_API FVoxtaConversationTask : public FVoxtaBaseTask
{
	GENERATED_BODY()

public:
	using FInstanceDataType = FVoxtaConversationTaskInstanceData;

	virtual const UStruct* GetInstanceDataType() const override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const override;
	virtual void ExitState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const override;

protected:
	virtual VoxtaClientState GetStateForTask(FStateTreeExecutionContext& context) const override { return VoxtaClientState::InConversation; }
};
