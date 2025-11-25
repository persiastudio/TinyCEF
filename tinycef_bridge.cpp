#include "tinycef_bridge.h"
#include <string.h>

static std::mutex g_mutex;
static std::vector<uint8_t> g_frame;
static int g_w = 0;
static int g_h = 0;
static bool g_ready = false;

void TinyCEFBridge_SetFrame(const uint8_t* src, int w, int h)
{
    std::lock_guard<std::mutex> lock(g_mutex);

    size_t size = (size_t)w * h * 4;

    g_frame.resize(size);
    memcpy(g_frame.data(), src, size);

    g_w = w;
    g_h = h;
    g_ready = true;
}

int TinyCEFBridge_CopyFrame(uint8_t* dst, size_t maxSize)
{
    std::lock_guard<std::mutex> lock(g_mutex);

    if (!g_ready)
        return 0;

    size_t required = (size_t)g_w * g_h * 4;
    if (required > maxSize)
        return 0;

    memcpy(dst, g_frame.data(), required);

    g_ready = false;
    return 1;
}

int TinyCEFBridge_FrameReady()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_ready ? 1 : 0;
}
