// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "CoreMinimal.h"
#include "VoxtaPayloads.generated.h"

// The structs in this file map 1:1 to the data structures that the VoxtaServer expects in requests/responses
// These should be kept exclusive for communication through the SignalR socket, and should not be used by any other system.
//
// NOTE: Never share nested types for multiple calls as the server responds with nonstandard structures frequently

// ====================
// NESTED TYPES
// ====================

USTRUCT()
struct FVoxtaPayload_WelcomeResponse_EntityData
{
	GENERATED_BODY()

	UPROPERTY()
	FString id;
	UPROPERTY()
	FString name;
};

USTRUCT()
struct FVoxtaPayload_ChatStartedResponse_EntityData
{
	GENERATED_BODY()

	UPROPERTY()
	FString id;
	UPROPERTY()
	FString name;
};

USTRUCT()
struct FVoxtaPayload_CharacterListLoadedResponse_Character
{
	GENERATED_BODY()

	UPROPERTY()
	FString id;
	UPROPERTY()
	FString name;
	UPROPERTY()
	FString creatorNotes;
	UPROPERTY()
	bool explicitContent = false;
	UPROPERTY()
	bool favorite = false;
	UPROPERTY(meta=(Optional))
	FString thumbnailUrl;
};

USTRUCT()
struct FVoxtaPayload_AuthenticateRequest_AudioCapabilities
{
	GENERATED_BODY()

	UPROPERTY()
	FString audioInput = TEXT("WebSocketStream");
	UPROPERTY()
	FString audioOutput = TEXT("Url");
	UPROPERTY()
	TArray<FString> acceptedAudioContentTypes = { TEXT("audio/x-wav") };
};

USTRUCT()
struct FVoxtaPayload_StartChatRequest_ContextData
{
	GENERATED_BODY()

	UPROPERTY()
	FString text;
};

USTRUCT()
struct FVoxtaPayload_ContextUpdatedResponse_ContextData
{
	GENERATED_BODY()

	UPROPERTY()
	FString text;
};

USTRUCT()
struct FVoxtaPayload_UpdateContextRequest_ContextData
{
	GENERATED_BODY()

	UPROPERTY()
	FString text;
};

USTRUCT()
struct FVoxtaPayload_ModuleRuntimeInstancesResponse_Instance
{
	GENERATED_BODY()

	UPROPERTY()
	FString id;
	UPROPERTY()
	FString name;
	UPROPERTY()
	FString label;
	UPROPERTY()
	FString status;
	UPROPERTY()
	FString createdAt;
};

USTRUCT()
struct FVoxtaPayload_ConfigurationResponse_Services_Entry
{
	GENERATED_BODY()

	UPROPERTY()
	FString name;
	UPROPERTY()
	FString id;
};

USTRUCT()
struct FVoxtaPayload_ConfigurationResponse_Services
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FVoxtaPayload_ConfigurationResponse_Services_Entry> textGen;
	UPROPERTY()
	TArray<FVoxtaPayload_ConfigurationResponse_Services_Entry> speechToText;
	UPROPERTY()
	TArray<FVoxtaPayload_ConfigurationResponse_Services_Entry> textToSpeech;
};

USTRUCT()
struct FVoxtaPayload_ChatStartedResponse_Services_Entry
{
	GENERATED_BODY()

	UPROPERTY()
	FString serviceName;
	UPROPERTY()
	FString serviceId;
};

USTRUCT()
struct FVoxtaPayload_ChatStartedResponse_Services
{
	GENERATED_BODY()

	UPROPERTY()
	FVoxtaPayload_ChatStartedResponse_Services_Entry textGen;
	UPROPERTY()
	FVoxtaPayload_ChatStartedResponse_Services_Entry speechToText;
	UPROPERTY()
	FVoxtaPayload_ChatStartedResponse_Services_Entry textToSpeech;
};

USTRUCT()
struct FVoxtaPayload_ConfigurationResponse_Configuration_Services_Entry
{
	GENERATED_BODY()

	UPROPERTY()
	FString defaultServiceId;
	UPROPERTY()
	bool enabled = false;
};

USTRUCT()
struct FVoxtaPayload_ConfigurationResponse_Configuration_Services
{
	GENERATED_BODY()

	UPROPERTY()
	FVoxtaPayload_ConfigurationResponse_Configuration_Services_Entry textGen;
	UPROPERTY()
	FVoxtaPayload_ConfigurationResponse_Configuration_Services_Entry speechToText;
	UPROPERTY()
	FVoxtaPayload_ConfigurationResponse_Configuration_Services_Entry textToSpeech;
	UPROPERTY()
	FVoxtaPayload_ConfigurationResponse_Configuration_Services_Entry actionInference;
};

USTRUCT()
struct FVoxtaPayload_ConfigurationResponse_Configuration
{
	GENERATED_BODY()

	UPROPERTY()
	FString id;
	UPROPERTY()
	FString name;
	UPROPERTY()
	bool isDefault = false;
	UPROPERTY()
	FVoxtaPayload_ConfigurationResponse_Configuration_Services services;
};

// ====================
// REQUEST PAYLOADS
// ====================

USTRUCT()
struct FVoxtaPayload_AuthenticateRequest
{
	GENERATED_BODY()

	UPROPERTY()
	FName action = TEXT("authenticate");
	UPROPERTY()
	FName client = TEXT("UnrealVoxta");
	UPROPERTY()
	FName clientVersion = TEXT("0.1.2a");
	UPROPERTY()
	TArray<FString> scope = { TEXT("role:app") };
	UPROPERTY()
	FVoxtaPayload_AuthenticateRequest_AudioCapabilities capabilities;
};

USTRUCT()
struct FVoxtaPayload_LoadCharactersRequest
{
	GENERATED_BODY()

	UPROPERTY()
	FName action = TEXT("loadCharactersList");
};

USTRUCT()
struct FVoxtaPayload_StartChatRequest
{
	GENERATED_BODY()

	UPROPERTY()
	FName action = TEXT("startChat");
	UPROPERTY()
	FName contextKey;
	UPROPERTY()
	TArray<FString> characterIds;
	UPROPERTY()
	TArray<FVoxtaPayload_StartChatRequest_ContextData> contexts;
};

USTRUCT()
struct FVoxtaPayload_StopChatRequest
{
	GENERATED_BODY()

	UPROPERTY()
	FName action = TEXT("stopChat");
	UPROPERTY()
	FString sessionId;
};

USTRUCT()
struct FVoxtaPayload_SendTextMessageRequest
{
	GENERATED_BODY()

	UPROPERTY()
	FName action = TEXT("send");
	UPROPERTY()
	FString sessionId;
	UPROPERTY()
	FString text;
	UPROPERTY()
	bool doReply = true;
	UPROPERTY()
	bool doCharacterActionInference = false;
};

USTRUCT()
struct FVoxtaPayload_SpeechPlaybackStartRequest
{
	GENERATED_BODY()

	UPROPERTY()
	FName action = TEXT("speechPlaybackStart");
	UPROPERTY()
	FString sessionId;
	UPROPERTY()
	FString messageId;
	UPROPERTY()
	int32 startIndex = 0;
	UPROPERTY()
	int32 endIndex = 0;
	UPROPERTY()
	FString duration;
};

USTRUCT()
struct FVoxtaPayload_SpeechPlaybackCompleteRequest
{
	GENERATED_BODY()

	UPROPERTY()
	FName action = TEXT("speechPlaybackComplete");
	UPROPERTY()
	FString sessionId;
	UPROPERTY()
	FString messageId;
};

USTRUCT()
struct FVoxtaPayload_UpdateContextRequest
{
	GENERATED_BODY()

	UPROPERTY()
	FName action = TEXT("updateContext");
	UPROPERTY()
	FString sessionId;
	UPROPERTY()
	FString contextKey;
	UPROPERTY()
	TArray<FVoxtaPayload_UpdateContextRequest_ContextData> contexts;
	UPROPERTY()
	TArray<FString> setFlags;
};

USTRUCT()
struct FVoxtaPayload_CharacterSpeechRequest
{
	GENERATED_BODY()

	UPROPERTY()
	FName action = TEXT("characterSpeechRequest");
	UPROPERTY()
	FString sessionId;
	UPROPERTY()
	FString text;
};

// ====================
// RESPONSE PAYLOADS
// ====================

USTRUCT()
struct FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString action;
};

USTRUCT()
struct FVoxtaPayload_WelcomeResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FVoxtaPayload_WelcomeResponse_EntityData user;
	UPROPERTY()
	FVoxtaPayload_WelcomeResponse_EntityData assistant;
	UPROPERTY()
	FVoxtaPayload_WelcomeResponse_EntityData favorite;
	UPROPERTY()
	FString voxtaServerVersion;
	UPROPERTY()
	FString apiVersion;
};

USTRUCT()
struct FVoxtaPayload_ModuleRuntimeInstancesResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FVoxtaPayload_ModuleRuntimeInstancesResponse_Instance> instances;
};

USTRUCT()
struct FVoxtaPayload_ConfigurationResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FVoxtaPayload_ConfigurationResponse_Services services;
	UPROPERTY()
	TArray<FVoxtaPayload_ConfigurationResponse_Configuration> configurations;
};

USTRUCT()
struct FVoxtaPayload_CharacterListLoadedResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FVoxtaPayload_CharacterListLoadedResponse_Character> characters;
};

USTRUCT()
struct FVoxtaPayload_ContextUpdatedResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY(meta=(Optional))
	TArray<FVoxtaPayload_ContextUpdatedResponse_ContextData> contexts;
};

USTRUCT()
struct FVoxtaPayload_ChatStartingResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString chatId;
	UPROPERTY()
	FString chatStyle;
	UPROPERTY()
	FString servicesConfigurationsSetId;
	UPROPERTY()
	FString sessionId;
};

USTRUCT()
struct FVoxtaPayload_ChatLoadingMessageResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString text;
	UPROPERTY()
	uint8 progress = 0;
	UPROPERTY()
	FString sessionId;
};

USTRUCT()
struct FVoxtaPayload_ChatStartedResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString chatId;
	UPROPERTY()
	FVoxtaPayload_ChatStartedResponse_EntityData user;
	UPROPERTY()
	TArray<FVoxtaPayload_ChatStartedResponse_EntityData> characters;
	UPROPERTY()
	FVoxtaPayload_ChatStartedResponse_Services services;
	UPROPERTY()
	FString sessionId;
};

USTRUCT()
struct FVoxtaPayload_ReplyStartResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString messageId;
	UPROPERTY()
	FString senderId;
};

USTRUCT()
struct FVoxtaPayload_ReplyChunkResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString messageId;
	UPROPERTY()
	FString senderId;
	UPROPERTY()
	int32 startIndex = 0;
	UPROPERTY()
	int32 endIndex = 0;
	UPROPERTY()
	FString text;
	UPROPERTY()
	FString audioUrl;
	UPROPERTY()
	bool isNarration = false;
};

USTRUCT()
struct FVoxtaPayload_ReplyEndResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString messageId;
	UPROPERTY()
	FString senderId;
};

USTRUCT()
struct FVoxtaPayload_ReplyCancelledResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString messageId;
	UPROPERTY()
	FString reason;
};

USTRUCT()
struct FVoxtaPayload_ChatUpdateResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString sessionId;
	UPROPERTY()
	FString messageId;
	UPROPERTY()
	FString senderId;
	UPROPERTY()
	FString text;
};

USTRUCT()
struct FVoxtaPayload_ChatClosedResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString chatId;
};

USTRUCT()
struct FVoxtaPayload_SpeechRecognitionResponse : public FVoxtaPayload_BaseResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString text;
};
