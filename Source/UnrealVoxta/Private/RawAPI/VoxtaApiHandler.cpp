// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "VoxtaApiHandler.h"
#include "JsonObjectConverter.h"
#include "VoxtaGlobals.h"
#include "VoxtaPayloads.h"
#include "VoxtaResponseDispatcher.h"
#include "VoxtaSocketHandler.h"
#include "UObject/FieldIterator.h"

const FName UVoxtaApiHandler::CLIENT_NAME = TEXT("UnrealVoxta");
const FName UVoxtaApiHandler::CLIENT_VERSION = TEXT("0.2.0");
const FName UVoxtaApiHandler::COMPATIBLE_SERVER_VERSION = TEXT("2025-11");
const FName UVoxtaApiHandler::VOXTA_CONTEXT_KEY = TEXT("UnrealVoxta - SimpleChat");

void UVoxtaApiHandler::Initialize()
{
	m_voxtaSocketHandler = NewObject<UVoxtaSocketHandler>(this);
	m_voxtaSocketHandler->m_OnSocketConnected.AddUObject(this, &UVoxtaApiHandler::OnSocketConnected);
	m_voxtaSocketHandler->m_OnSocketConnectionError.AddUObject(this, &UVoxtaApiHandler::OnSocketConnectionError);
	m_voxtaSocketHandler->m_OnSocketClosed.AddUObject(this, &UVoxtaApiHandler::OnSocketClosed);
	m_voxtaSocketHandler->m_OnSocketMessageReceived.AddUObject(this, &UVoxtaApiHandler::OnMessageReceived);

	RegisterResponseRoute<FVoxtaPayload_WelcomeResponse>(TEXT("welcome"));
	RegisterResponseRoute<FVoxtaPayload_ModuleRuntimeInstancesResponse>(TEXT("moduleRuntimeInstances"));
	RegisterResponseRoute<FVoxtaPayload_ConfigurationResponse>(TEXT("configuration"));
	RegisterResponseRoute<FVoxtaPayload_CharacterListLoadedResponse>(TEXT("charactersListLoaded"));
	RegisterResponseRoute<FVoxtaPayload_ContextUpdatedResponse>(TEXT("contextUpdated"));
	RegisterResponseRoute<FVoxtaPayload_ChatStartingResponse>(TEXT("chatStarting"));
	RegisterResponseRoute<FVoxtaPayload_ChatLoadingMessageResponse>(TEXT("chatLoadingMessage"));
	RegisterResponseRoute<FVoxtaPayload_ChatStartedResponse>(TEXT("chatStarted"));
	RegisterResponseRoute<FVoxtaPayload_ReplyStartResponse>(TEXT("replyStart"));
	RegisterResponseRoute<FVoxtaPayload_ReplyChunkResponse>(TEXT("replyChunk"));
	RegisterResponseRoute<FVoxtaPayload_ReplyEndResponse>(TEXT("replyEnd"));
	RegisterResponseRoute<FVoxtaPayload_ReplyCancelledResponse>(TEXT("replyCancelled"));
	RegisterResponseRoute<FVoxtaPayload_ChatUpdateResponse>(TEXT("update"));
	RegisterResponseRoute<FVoxtaPayload_ChatClosedResponse>(TEXT("chatClosed"));
	RegisterResponseRoute<FVoxtaPayload_SpeechRecognitionResponse>(TEXT("speechRecognitionPartial"));
	RegisterResponseRoute<FVoxtaPayload_SpeechRecognitionResponse>(TEXT("speechRecognitionEnd"));
	RegisterResponseRoute<FVoxtaPayload_SpeechPlaybackCompleteResponse>(TEXT("speechPlaybackComplete"));
}
void UVoxtaApiHandler::EstablishConnection(const FString& ipv4Address, int port) const
{
	m_voxtaSocketHandler->EstablishConnection(ipv4Address, port);
}
void UVoxtaApiHandler::Disconnect() const
{
	m_voxtaSocketHandler->Disconnect();
}
bool UVoxtaApiHandler::TrySendAuthenticatePayload(const FName& clientName, const FName& version) const
{
	FVoxtaPayload_AuthenticateRequest requestPayload;
	requestPayload.client = clientName;
	requestPayload.clientVersion = version;
	return TrySendPayloadInternal(requestPayload, TEXT("FVoxtaAuthenticateRequest"));
}
bool UVoxtaApiHandler::TrySendLoadCharactersPayload() const
{
	return TrySendPayloadInternal(FVoxtaPayload_LoadCharactersRequest(), TEXT("FVoxtaLoadCharactersRequest"));
}
bool UVoxtaApiHandler::TrySendStartChatPayload(const FString& characterId, const FString& chatContext) const
{
	FVoxtaPayload_StartChatRequest_ContextData contextData;
	contextData.text = chatContext;

	FVoxtaPayload_StartChatRequest requestPayload;
	requestPayload.characterIds.Add(characterId);
	requestPayload.contextKey = VOXTA_CONTEXT_KEY;
	requestPayload.contexts.Add(contextData);
	return TrySendPayloadInternal(requestPayload, TEXT("FVoxtaStartChatRequest"));
}
bool UVoxtaApiHandler::TrySendStopChatPayload(const FString& sessionId) const
{
	FVoxtaPayload_StopChatRequest requestPayload;
	requestPayload.sessionId = sessionId;
	return TrySendPayloadInternal(requestPayload, TEXT("FVoxtaStopChatRequest"));
}
bool UVoxtaApiHandler::TrySendSendTextMessagePayload(const FString& sessionId, const FString& text) const
{
	FVoxtaPayload_SendTextMessageRequest requestPayload;
	requestPayload.sessionId = sessionId;
	requestPayload.text = text;
	return TrySendPayloadInternal(requestPayload, TEXT("FVoxtaSendTextMessageRequest"));
}
bool UVoxtaApiHandler::TrySendSpeechPlaybackCompletePayload(const FString& sessionId, const FString& messageId) const
{
	FVoxtaPayload_SpeechPlaybackCompleteRequest requestPayload;
	requestPayload.sessionId = sessionId;
	requestPayload.messageId = messageId;
	return TrySendPayloadInternal(requestPayload, TEXT("FVoxtaSpeechPlaybackCompleteRequest"));
}
template <typename T>
TMulticastDelegate<void(const T&)>& UVoxtaApiHandler::OnResponse()
{
    const FName structName = T::StaticStruct()->GetFName();
    TSharedPtr<IVoxtaResponseDispatcher>& dispatcher = m_responseDispatchers.FindOrAdd(structName);
    if (!dispatcher.IsValid())
    {
        dispatcher = MakeShared<TVoxtaResponseDispatcher<T>>();
    }
    return StaticCastSharedPtr<TVoxtaResponseDispatcher<T>>(dispatcher)->m_Delegate;
}
void UVoxtaApiHandler::OnSocketConnected()
{
	m_OnConnected.Broadcast();
}
void UVoxtaApiHandler::OnSocketConnectionError(const FString& error)
{
	m_OnConnectionError.Broadcast(error);
}
void UVoxtaApiHandler::OnSocketClosed()
{
	m_OnDisconnected.Broadcast();
}
void UVoxtaApiHandler::OnMessageReceived(const TSharedPtr<FJsonObject>& jsonObject)
{
	ensureAlways(jsonObject.IsValid());

	FString action;
	if (!jsonObject->TryGetStringField(TEXT("$type"), action) &&
		!jsonObject->TryGetStringField(TEXT("action"), action))
	{
		UE_LOGFMT(LogVoxta, Error, "[{0}] Failed to extract action from message: {1}", StaticClass()->GetName());
		return;
	}

	if (const TFunction<void(const TSharedPtr<FJsonObject>&)>* route = m_responseRoutes.Find(action))
	{
		UE_LOGFMT(LogVoxta, Verbose, "[{0}] Calling response handler for action {1} ...", StaticClass()->GetName(), action);
		(*route)(jsonObject);
	}
	else
	{
		UE_LOGFMT(LogVoxta, Warning, "[{0}] No route registered for action: {1}", StaticClass()->GetName(), action);
	}
}
template <typename T>
bool UVoxtaApiHandler::TrySendPayloadInternal(const T& payload, const TCHAR* payloadName) const
{
	const TSharedPtr<FJsonObject> jsonObject = FJsonObjectConverter::UStructToJsonObject(payload);
	if (jsonObject.IsValid())
	{
		return m_voxtaSocketHandler->TrySendPayload(jsonObject.Get());
	}
	UE_LOGFMT(LogVoxta, Error, "[{0}] Failed to serialize {1}.", StaticClass()->GetName(), payloadName);
	return false;
}
template <typename T>
void UVoxtaApiHandler::RegisterResponseRoute(const FString& actionName)
{
	m_responseRoutes.Add(actionName, [this](const TSharedPtr<FJsonObject>& jsonObject)
	{
#if WITH_EDITOR
		FString validationError;
		if (!ValidateJsonObjectAgainstStruct(T::StaticStruct(), jsonObject, validationError))
		{
			UE_LOGFMT(LogVoxta, Error, "[{0}] Validation failed for {1}: {2}", StaticClass()->GetName(), T::StaticStruct()->GetName(), validationError);
			ensureAlways(validationError.IsEmpty());
			return;
		}
#endif

		T response;
		if (FJsonObjectConverter::JsonObjectToUStruct(jsonObject.ToSharedRef(), &response))
		{
			UE_LOGFMT(LogVoxta, Verbose, "[{0}] Broadcasting response...", StaticClass()->GetName());
			BroadcastResponse<T>(response);
		}
		else
		{
			UE_LOGFMT(LogVoxta, Error, "[{0}] Failed to deserialize {1}", StaticClass()->GetName(), *T::StaticStruct()->GetName());
		}
	});
}
template <typename T>
void UVoxtaApiHandler::BroadcastResponse(const T& response)
{
	const FName structName = T::StaticStruct()->GetFName();
	const TSharedPtr<IVoxtaResponseDispatcher>* dispatcher = m_responseDispatchers.Find(structName);

	if (!dispatcher || !dispatcher->IsValid())
	{
		UE_LOGFMT(LogVoxta, Warning, "[{0}] No listeners registered for response {1}.", StaticClass()->GetName(), structName.ToString());
		return;
	}

	UE_LOGFMT(LogVoxta, Verbose, "[{0}] Dispatching response...", StaticClass()->GetName());
	StaticCastSharedPtr<TVoxtaResponseDispatcher<T>>(*dispatcher)->m_Delegate.Broadcast(response);
}
template <typename T>
bool UVoxtaApiHandler::ParseResponseInternal(const FString& jsonString, T& outResponse)
{
	return FJsonObjectConverter::JsonObjectStringToUStruct(jsonString, &outResponse, 0, 0);
}
#if WITH_EDITOR
bool UVoxtaApiHandler::ValidateJsonObjectAgainstStruct(
	const UStruct* structDefinition,
	const TSharedPtr<FJsonObject>& jsonObject,
	FString& outError,
	const FString& pathPrefix)
{
	if (!structDefinition || !jsonObject.IsValid())
	{
		outError = TEXT("Invalid struct definition or null JSON object.");
		return false;
	}

	for (TFieldIterator<FProperty> it(structDefinition); it; ++it)
	{
		const FProperty* property = *it;
		if (!property)
		{
			continue;
		}

		if (property->HasAnyPropertyFlags(CPF_Transient) || property->HasMetaData(TEXT("Optional")))
		{
			continue;
		}

		const FString propName = property->GetName();
		const FString fullPath = pathPrefix.IsEmpty()
			? propName
			: FString::Printf(TEXT("%s.%s"), *pathPrefix, *propName);

		if (propName.Equals(TEXT("action"), ESearchCase::IgnoreCase))
		{
			if (jsonObject->HasField(TEXT("action")) || jsonObject->HasField(TEXT("$type")))
			{
				continue;
			}
		}

		const TSharedPtr<FJsonValue> fieldValue = jsonObject->TryGetField(propName);
		if (!fieldValue.IsValid() || fieldValue->IsNull())
		{
			outError = FString::Printf(TEXT("Missing or null required field: '%s'"), *fullPath);
			return false;
		}

		if (const FStructProperty* structProp = CastField<FStructProperty>(property))
		{
			const TSharedPtr<FJsonObject>* childObject = nullptr;
			if (jsonObject->TryGetObjectField(propName, childObject) && childObject && childObject->IsValid())
			{
				if (!ValidateJsonObjectAgainstStruct(structProp->Struct, *childObject, outError, fullPath))
				{
					return false;
				}
			}
			else
			{
				outError = FString::Printf(TEXT("Field '%s' was expected to be a JSON Object."), *fullPath);
				return false;
			}
		}
		else if (const FArrayProperty* arrayProp = CastField<FArrayProperty>(property))
		{
			if (const FStructProperty* innerStructProp = CastField<FStructProperty>(arrayProp->Inner))
			{
				const TArray<TSharedPtr<FJsonValue>>* childArray = nullptr;
				if (jsonObject->TryGetArrayField(propName, childArray) && childArray)
				{
					for (int32 i = 0; i < childArray->Num(); ++i)
					{
						const TSharedPtr<FJsonValue>& itemValue = (*childArray)[i];
						if (!itemValue.IsValid() || itemValue->Type != EJson::Object)
						{
							outError = FString::Printf(TEXT("Element %d in array '%s' is not an Object."), i, *fullPath);
							return false;
						}

						const FString elemPath = FString::Printf(TEXT("%s[%d]"), *fullPath, i);
						if (!ValidateJsonObjectAgainstStruct(innerStructProp->Struct, itemValue->AsObject(), outError, elemPath))
						{
							return false;
						}
					}
				}
				else
				{
					outError = FString::Printf(TEXT("Field '%s' was expected to be a JSON Array."), *fullPath);
					return false;
				}
			}
		}
	}
	return true;
}
#endif
