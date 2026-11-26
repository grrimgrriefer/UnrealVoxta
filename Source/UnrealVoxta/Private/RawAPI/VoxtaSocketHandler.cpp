// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "VoxtaSocketHandler.h"
#include "IHubConnection.h"
#include "SignalRSubsystem.h"
#include "VoxtaGlobals.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"

const FString UVoxtaSocketHandler::SEND_MESSAGE_EVENT_NAME = TEXT("SendMessage");
const FString UVoxtaSocketHandler::RECEIVE_MESSAGE_EVENT_NAME = TEXT("ReceiveMessage");

void UVoxtaSocketHandler::EstablishConnection(const FString& ipv4Address, int port)
{
	m_hub = GEngine->GetEngineSubsystem<USignalRSubsystem>()->CreateHubConnection(
		FString::Format(*FString(TEXT("http://{0}:{1}/hub")), {
			ipv4Address,
			port
		}));

	m_hub->OnConnected().AddUObject(this, &UVoxtaSocketHandler::OnConnected);
	m_hub->OnConnectionError().AddUObject(this, &UVoxtaSocketHandler::OnConnectionError);
	m_hub->OnClosed().AddUObject(this, &UVoxtaSocketHandler::OnClosed);
	m_hub->OnJson(RECEIVE_MESSAGE_EVENT_NAME).BindUObject(this, &UVoxtaSocketHandler::OnReceivedJsonMessage);
	m_hub->Start();
}

void UVoxtaSocketHandler::Disconnect() const
{
	if (m_hub.IsValid())
	{
		m_hub->OnConnected().RemoveAll(this);
		m_hub->OnConnectionError().RemoveAll(this);
		m_hub->OnClosed().RemoveAll(this);
		m_hub->OnJson(RECEIVE_MESSAGE_EVENT_NAME).Unbind();

		m_hub->Stop();
	}
}

bool UVoxtaSocketHandler::TrySendPayload(const FJsonObject* payload) const
{
	ensureAlways(m_hub.IsValid());
	if (!m_hub.IsValid() || !payload)
	{
		return false;
	}

	TSharedRef<FJsonObject> formattedPayload = MakeShared<FJsonObject>();
	if (const TSharedPtr<FJsonValue> actionValue = payload->TryGetField(TEXT("action")))
	{
		formattedPayload->SetField(TEXT("$type"), actionValue);
	}
	else if (const TSharedPtr<FJsonValue> typeValue = payload->TryGetField(TEXT("$type")))
	{
		formattedPayload->SetField(TEXT("$type"), typeValue);
	}

	for (const auto& pair : payload->Values)
	{
		if (pair.Key != TEXT("action") && pair.Key != TEXT("$type"))
		{
			formattedPayload->SetField(pair.Key, pair.Value);
		}
	}

	m_hub->SendJson(SEND_MESSAGE_EVENT_NAME, formattedPayload);
	return true;
}

void UVoxtaSocketHandler::OnConnected()
{
	UE_LOGFMT(LogVoxta, Log, "[{0}] Socket connected", StaticClass()->GetName());
	m_OnSocketConnected.Broadcast();
}

void UVoxtaSocketHandler::OnConnectionError(const FString& error)
{
	UE_LOGFMT(LogVoxta, Error, "[{0}] Socket connection error: {1}", StaticClass()->GetName(), error);
	m_OnSocketConnectionError.Broadcast(error);
}

void UVoxtaSocketHandler::OnClosed()
{
	m_OnSocketClosed.Broadcast();
}

void UVoxtaSocketHandler::OnReceivedJsonMessage(const TArray<TSharedPtr<FJsonValue>>& payload)
{
	if (payload.IsEmpty() || payload[0]->Type != EJson::Object)
	{
		UE_LOGFMT(LogVoxta, Error, "[{0}] Received invalid message from server.", StaticClass()->GetName());
		return;
	}

	m_OnSocketMessageReceived.Broadcast(payload[0]->AsObject());
}
