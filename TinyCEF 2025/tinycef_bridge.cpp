// tinycef_bridge.cpp - V2.0 PER-SLOT BRIDGE
#include "tinycef_bridge.h"
#include <string.h>
#include <algorithm>

struct FrameBridge
{
    std::vector<uint8_t> back;
    std::vector<uint8_t> front;
    int w = 0;
    int h = 0;
    bool ready = false;
    std::mutex mutex;
    size_t total_frames = 0;
    size_t last_cleanup = 0;
};

static FrameBridge g_bridges[TINYCEF_MAX_BROWSERS];
static const size_t CLEANUP_INTERVAL = 300;

void TinyCEFBridge_InitAll()
{
    // Nao e possivel copiar FrameBridge (std::mutex).
    // Ja foi zero-inicializado na declaracao static. Reset manual:
    for (int i = 0; i < TINYCEF_MAX_BROWSERS; i++)
    {
        TinyCEFBridge_Cleanup(i);
    }
}

void TinyCEFBridge_SetFrame(int slot_id, const uint8_t* src, int w, int h)
{
    if (slot_id < 0 || slot_id >= TINYCEF_MAX_BROWSERS) return;

    FrameBridge& bridge = g_bridges[slot_id];
    std::lock_guard<std::mutex> lock(bridge.mutex);

    size_t size = (size_t)w * h * 4;

    bridge.total_frames++;

    // Limpeza periodica
    if (bridge.total_frames - bridge.last_cleanup >= CLEANUP_INTERVAL)
    {
        bridge.back.clear();
        bridge.back.shrink_to_fit();
        bridge.front.clear();
        bridge.front.shrink_to_fit();
        bridge.last_cleanup = bridge.total_frames;
    }

    if (bridge.back.capacity() < size)
    {
        bridge.back.reserve(size);
    }

    bridge.back.assign(src, src + size);
    std::swap(bridge.back, bridge.front);

    bridge.w = w;
    bridge.h = h;
    bridge.ready = true;
}

int TinyCEFBridge_CopyFrame(int slot_id, uint8_t* dst, size_t maxSize)
{
    if (slot_id < 0 || slot_id >= TINYCEF_MAX_BROWSERS) return 0;

    FrameBridge& bridge = g_bridges[slot_id];
    std::lock_guard<std::mutex> lock(bridge.mutex);

    if (!bridge.ready) return 0;
    bridge.ready = false;

    size_t required = (size_t)bridge.w * bridge.h * 4;
    if (required > maxSize || required == 0) return 0;

    memcpy(dst, bridge.front.data(), required);
    return 1;
}

int TinyCEFBridge_FrameReady(int slot_id)
{
    if (slot_id < 0 || slot_id >= TINYCEF_MAX_BROWSERS) return 0;

    FrameBridge& bridge = g_bridges[slot_id];
    std::lock_guard<std::mutex> lock(bridge.mutex);
    return bridge.ready ? 1 : 0;
}

void TinyCEFBridge_Cleanup(int slot_id)
{
    if (slot_id < 0 || slot_id >= TINYCEF_MAX_BROWSERS) return;

    FrameBridge& bridge = g_bridges[slot_id];
    std::lock_guard<std::mutex> lock(bridge.mutex);

    bridge.back.clear();
    bridge.back.shrink_to_fit();
    bridge.front.clear();
    bridge.front.shrink_to_fit();
    bridge.w = 0;
    bridge.h = 0;
    bridge.ready = false;
    bridge.total_frames = 0;
    bridge.last_cleanup = 0;
}

void TinyCEFBridge_CleanupAll()
{
    for (int i = 0; i < TINYCEF_MAX_BROWSERS; i++)
    {
        TinyCEFBridge_Cleanup(i);
    }
}