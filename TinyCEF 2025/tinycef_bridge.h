#pragma once
#include <stdint.h>
#include <vector>
#include <mutex>

void TinyCEFBridge_SetFrame(const uint8_t* src, int w, int h);
int  TinyCEFBridge_CopyFrame(uint8_t* dst, size_t maxSize);
int  TinyCEFBridge_FrameReady();
void TinyCEFBridge_Cleanup(); // NOVA: Limpeza forçada
