// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#include "VoxtaStateTreeTags.h"

// Request meaning external asked and Subsystem invoked on statetree
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Request_Connection, "Voxta.Request.Connection");
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Request_StartChat, "Voxta.Request.StartChat");
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Request_StopChat, "Voxta.Request.StopChat");
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Request_SendUserMessage, "Voxta.Request.SendUserMessage");
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Request_MarkPlaybackCompleted, "Voxta.Request.MarkPlaybackCompleted");

// Notify meaning internal invoked and Subsystem forwarded to statetree
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Notify_SocketConnected, "Voxta.Notify.SocketConnected");
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Notify_StartedChat, "Voxta.Notify.StartedChat");
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Notify_EndedChat, "Voxta.Notify.EndedChat");
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Notify_ReplyStarted, "Voxta.Notify.ReplyStarted");
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Notify_ReplyEnded, "Voxta.Notify.ReplyEnded");
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Notify_ReplyCancelled, "Voxta.Notify.ReplyCancelled");
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Notify_PlaybackCompleted, "Voxta.Notify.PlaybackCompleted");

// Signal meaning invoked from a statetree task itself
UE_DEFINE_GAMEPLAY_TAG(TAG_Voxta_Signal_Authenticated, "Voxta.Signal.Authenticated");
