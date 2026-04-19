// tinycef_bridge.h - V2.0 PER-SLOT BRIDGE
#pragma once
#include <stdint.h>
#include <vector>
#include <mutex>

#define TINYCEF_MAX_BROWSERS 5

void TinyCEFBridge_SetFrame(int slot_id, const uint8_t* src, int w, int h);
int  TinyCEFBridge_CopyFrame(int slot_id, uint8_t* dst, size_t maxSize);
int  TinyCEFBridge_FrameReady(int slot_id);
void TinyCEFBridge_Cleanup(int slot_id);
void TinyCEFBridge_InitAll();
void TinyCEFBridge_CleanupAll();