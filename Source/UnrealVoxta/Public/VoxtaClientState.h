// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "VoxtaClientState.generated.h"

/**
 * VoxtaClientState
 * Contains the possible states that can be reported by the VoxtaClient when polled.
 *
 * Used by communication between the UVoxtaClient and external systems. (VoxtaAudioInput, blueprints, etc.)
 * Can be fetched via GetCurrentState or through the VoxtaClientStateChangedEvent.
 */
UENUM(BlueprintType, Category = "Voxta")
enum class VoxtaClientState : uint8
{
	Invalid = 255,
	Disconnected = 0			UMETA(DisplayName = "Disconnected"),
	AttemptingToConnect			UMETA(DisplayName = "AttemptingToConnect"),
	Connected					UMETA(DisplayName = "Connected"),

	AttemptingToAuthenticate	UMETA(DisplayName = "AttemptingToAuthenticate"),
	Authenticated				UMETA(DisplayName = "Authenticated"),

	Idle						UMETA(DisplayName = "Idle"),
	AttemptingToStartChat		UMETA(DisplayName = "AttemptingToStartChat"),
	InConversation				UMETA(DisplayName = "InConversation"),

	GeneratingReply				UMETA(DisplayName = "GeneratingReply"),
	AudioPlayback				UMETA(DisplayName = "AudioPlayback"),
	WaitingForUserResponse		UMETA(DisplayName = "WaitingForUserResponse")
};
