// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "VoxtaBaseTask.h"
#include "VoxtaClientState.h"
#include "VoxtaConversationCharacterTask.generated.h"

class UVoxtaApiHandler;
class UVoxtaStateTreeSubsystem;

USTRUCT(BlueprintType)
struct UNREALVOXTA_API FVoxtaCompletePlaybackPayload
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chat")
	FString m_MessageId;
};

USTRUCT()
struct UNREALVOXTA_API FVoxtaConversationCharacterTaskInstanceData
{
	GENERATED_BODY()

	FDelegateHandle m_ReplyStartDelegateHandle;
	FDelegateHandle m_ReplyChunkDelegateHandle;
	FDelegateHandle m_ReplyEndDelegateHandle;
	FDelegateHandle m_ReplyCancelledDelegateHandle;
	FDelegateHandle m_SpeechPlaybackCompleteDelegateHandle;

	FString m_PendingPlaybackCompleteMessageId;
};

/**
 * Handles incoming character reply events and sends playback completion acknowledgements to the server.
 */
USTRUCT(meta = (DisplayName = "Voxta Character Reply", Category = "Voxta"))
struct UNREALVOXTA_API FVoxtaConversationCharacterTask : public FVoxtaBaseTask
{
	GENERATED_BODY()

public:
	using FInstanceDataType = FVoxtaConversationCharacterTaskInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const override;
	virtual void ExitState(FStateTreeExecutionContext& context, const FStateTreeTransitionResult& transitions) const override;
	// Note: tick only gets called with events on the statetree queue!
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& context, const float deltaTime) const override;

protected:
	virtual VoxtaClientState GetStateForTask(FStateTreeExecutionContext& context) const override { return VoxtaClientState::InConversation; }
};
