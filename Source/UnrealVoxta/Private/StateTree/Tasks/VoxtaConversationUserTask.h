// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "VoxtaBaseTask.h"
#include "VoxtaClientState.h"
#include "VoxtaConversationUserTask.generated.h"

class UVoxtaApiHandler;
class UVoxtaStateTreeSubsystem;

USTRUCT(BlueprintType)
struct UNREALVOXTA_API FVoxtaSendUserMessagePayload
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chat")
	FString m_MessageText;
};

USTRUCT()
struct UNREALVOXTA_API FVoxtaUserConversationTaskInstanceData
{
	GENERATED_BODY()

	FDelegateHandle m_ChatUpdateDelegateHandle;
};

/**
 * Handles outgoing user messages and incoming user message echoes during an active conversation.
 */
USTRUCT(meta = (DisplayName = "Voxta User Conversation", Category = "Voxta"))
struct UNREALVOXTA_API FVoxtaConversationUserTask : public FVoxtaBaseTask
{
	GENERATED_BODY()

public:
	using FInstanceDataType = FVoxtaUserConversationTaskInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const override;
	virtual void ExitState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const override;
	// Note: tick only gets called with events on the statetree queue!
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& context, const float deltaTime) const override;

protected:
	virtual VoxtaClientState GetStateForTask(FStateTreeExecutionContext& context) const override { return VoxtaClientState::InConversation; }
};
