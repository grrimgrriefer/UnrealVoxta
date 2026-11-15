// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

#pragma once

#include "NativeGameplayTags.h"

// Request meaning external asked and Subsystem invoked on statetree
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Request_Connection);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Request_StartChat);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Request_StopChat);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Request_SendUserMessage);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Request_MarkPlaybackCompleted);

// Notify meaning internal invoked and Subsystem forwarded to statetree
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Notify_SocketConnected);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Notify_StartedChat);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Notify_EndedChat);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Notify_ReplyStarted);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Notify_ReplyEnded);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Notify_ReplyCancelled);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Notify_PlaybackCompleted);

// Signal meaning invoked from a statetree task itself
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Voxta_Signal_Authenticated);
