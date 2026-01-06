#include "tinycef_bridge.h"
#include <string.h>
#include <algorithm>

static std::mutex g_mutex;

// Double buffering para evitar race conditions + leak
static std::vector<uint8_t> g_frame_back;  // CEF escreve aqui
static std::vector<uint8_t> g_frame_front; // GM lê daqui

static int g_w = 0;
static int g_h = 0;
static bool g_ready = false;

// Contador de frames para detectar acúmulo
static size_t g_total_frames = 0;
static size_t g_last_cleanup_frame = 0;
static const size_t CLEANUP_INTERVAL = 300; // A cada 300 frames (5 segundos a 60fps)

void TinyCEFBridge_SetFrame(const uint8_t* src, int w, int h)
{
    std::lock_guard<std::mutex> lock(g_mutex);

    size_t size = (size_t)w * h * 4;

    g_total_frames++;

    // CORREÇÃO 1: Forçar limpeza periódica para evitar fragmentação
    if (g_total_frames - g_last_cleanup_frame >= CLEANUP_INTERVAL)
    {
        // Liberar memória não utilizada
        g_frame_back.clear();
        g_frame_back.shrink_to_fit();

        g_frame_front.clear();
        g_frame_front.shrink_to_fit();

        g_last_cleanup_frame = g_total_frames;
    }

    // CORREÇÃO 2: Usar reserve + assign ao invés de resize + memcpy
    // Isso evita crescimento desnecessário do vector
    if (g_frame_back.capacity() < size)
    {
        g_frame_back.reserve(size);
    }

    g_frame_back.assign(src, src + size);

    // Swap buffers (double buffering)
    std::swap(g_frame_back, g_frame_front);

    g_w = w;
    g_h = h;
    g_ready = true;
}

int TinyCEFBridge_CopyFrame(uint8_t* dst, size_t maxSize)
{
    std::lock_guard<std::mutex> lock(g_mutex);

    // CORREÇÃO 3: Resetar ANTES de checar, para evitar leituras duplicadas
    if (!g_ready)
        return 0;

    g_ready = false; // Marcar como consumido IMEDIATAMENTE

    size_t required = (size_t)g_w * g_h * 4;
    if (required > maxSize || required == 0)
        return 0;

    // Copiar do buffer front (não está sendo escrito pelo CEF)
    memcpy(dst, g_frame_front.data(), required);

    return 1;
}

int TinyCEFBridge_FrameReady()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_ready ? 1 : 0;
}

// NOVA FUNÇÃO: Forçar limpeza manual
void TinyCEFBridge_Cleanup()
{
    std::lock_guard<std::mutex> lock(g_mutex);

    g_frame_back.clear();
    g_frame_back.shrink_to_fit();

    g_frame_front.clear();
    g_frame_front.shrink_to_fit();

    g_w = 0;
    g_h = 0;
    g_ready = false;
    g_total_frames = 0;
    g_last_cleanup_frame = 0;
}
