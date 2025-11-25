#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include "tinycef.h"
#include "tinycef_app.h"
#include "tinycef_client.h"
#include "tinycef_bridge.h"

#include "include/cef_app.h"
#include "include/cef_browser.h"
#include "include/cef_command_line.h"
#include "include/wrapper/cef_helpers.h"

#include <string>

// =======================================================
// Globais
// =======================================================
static CefRefPtr<TinyCEFClient> g_client = nullptr;
static CefRefPtr<CefBrowser> g_browser = nullptr;
static bool g_initialized = false;

// =======================================================
// Caminho do Subprocesso
// =======================================================
static std::wstring GetSubprocessPath()
{
    wchar_t module_path[MAX_PATH];
    GetModuleFileNameW(NULL, module_path, MAX_PATH);

    std::wstring dir = module_path;
    size_t pos = dir.find_last_of(L"\\/");
    if (pos != std::wstring::npos)
        dir = dir.substr(0, pos);

    return dir + L"\\TinyCEF-SP.exe";
}

// =======================================================
// tinycef_init
// =======================================================
DLL_EXPORT double tinycef_init(double width, double height)
{
    if (g_initialized)
        return 1;

    CefMainArgs main_args(GetModuleHandle(NULL));

    int exit_code = CefExecuteProcess(main_args, nullptr, nullptr);
    if (exit_code >= 0)
        return exit_code;

    CefSettings settings = {};
    settings.no_sandbox = true;
    settings.windowless_rendering_enabled = true;
    settings.external_message_pump = false;

    std::wstring sp = GetSubprocessPath();
    CefString(&settings.browser_subprocess_path).FromWString(sp);

    // =======================================================
    // FLAGS CEF – GPU OFF
    // =======================================================
    {
        CefRefPtr<CefCommandLine> cmd = CefCommandLine::GetGlobalCommandLine();

        cmd->AppendSwitch("disable-gpu");
        cmd->AppendSwitch("disable-gpu-compositing");
        cmd->AppendSwitch("disable-gpu-vsync");
        cmd->AppendSwitch("disable-software-rasterizer");

        cmd->AppendSwitchWithValue("force-device-scale-factor", "1");
        cmd->AppendSwitch("enable-begin-frame-scheduling");
    }

    CefInitialize(main_args, settings, new TinyCEFApp(), nullptr);

    // Cria client
    g_client = new TinyCEFClient((int)width, (int)height);

    CefBrowserSettings bset = {};
    bset.windowless_frame_rate = 120; // <<< TinyBox OS usa 120 FPS

    CefWindowInfo info;
    info.SetAsWindowless(NULL);

    // OBS: URL vazia — TBOS chamará tinycef_load_url() depois
    CefBrowserHost::CreateBrowserSync(
        info,
        g_client,
        "",        // <<< SEM URL FIXA
        bset,
        nullptr,
        nullptr
    );

    g_browser = g_client->GetBrowser();
    g_initialized = true;

    return 0;
}

// =======================================================
// Navegação
// =======================================================
DLL_EXPORT double tinycef_load_url(const wchar_t* url)
{
    if (g_browser)
        g_browser->GetMainFrame()->LoadURL(url);
    return 0;
}

// =======================================================
// Cópia de frame
// =======================================================
DLL_EXPORT double tinycef_copy_to_memory(double dst_ptr, double maxSize)
{
    return TinyCEFBridge_CopyFrame(
        (uint8_t*)(uintptr_t)dst_ptr,
        (size_t)maxSize
    );
}

DLL_EXPORT double tinycef_frame_ready()
{
    return TinyCEFBridge_FrameReady();
}

DLL_EXPORT double tinycef_do_message_loop_work()
{
    CefDoMessageLoopWork();
    return 0;
}

// =======================================================
// Shutdown
// =======================================================
DLL_EXPORT double tinycef_shutdown()
{
    if (g_browser)
        g_browser->GetHost()->CloseBrowser(true);

    CefShutdown();
    g_initialized = false;
    return 0;
}

// =======================================================
// Mouse
// =======================================================
DLL_EXPORT double tinycef_mouse_move(double x, double y)
{
    if (!g_browser) return 0;

    CefMouseEvent ev;
    ev.x = (int)x;
    ev.y = (int)y;

    g_browser->GetHost()->SendMouseMoveEvent(ev, false);
    return 0;
}

DLL_EXPORT double tinycef_mouse_down(double x, double y, double button)
{
    if (!g_browser) return 0;

    CefMouseEvent ev;
    ev.x = (int)x;
    ev.y = (int)y;

    CefBrowserHost::MouseButtonType bt = MBT_LEFT;
    if ((int)button == 1) bt = MBT_RIGHT;
    if ((int)button == 2) bt = MBT_MIDDLE;

    g_browser->GetHost()->SendMouseClickEvent(ev, bt, false, 1);
    return 0;
}

DLL_EXPORT double tinycef_mouse_up(double x, double y, double button)
{
    if (!g_browser) return 0;

    CefMouseEvent ev;
    ev.x = (int)x;
    ev.y = (int)y;

    CefBrowserHost::MouseButtonType bt = MBT_LEFT;
    if ((int)button == 1) bt = MBT_RIGHT;
    if ((int)button == 2) bt = MBT_MIDDLE;

    g_browser->GetHost()->SendMouseClickEvent(ev, bt, true, 1);
    return 0;
}

DLL_EXPORT double tinycef_mouse_wheel(double x, double y, double delta)
{
    if (!g_browser) return 0;

    CefMouseEvent ev;
    ev.x = (int)x;
    ev.y = (int)y;

    g_browser->GetHost()->SendMouseWheelEvent(ev, 0, (int)delta);
    return 0;
}

// =======================================================
// Teclado
// =======================================================
DLL_EXPORT double tinycef_key_down(double key)
{
    if (!g_browser) return 0;

    CefKeyEvent ev;
    ev.type = KEYEVENT_KEYDOWN;
    ev.windows_key_code = (int)key;

    g_browser->GetHost()->SendKeyEvent(ev);
    return 0;
}

DLL_EXPORT double tinycef_key_up(double key)
{
    if (!g_browser) return 0;

    CefKeyEvent ev;
    ev.type = KEYEVENT_KEYUP;
    ev.windows_key_code = (int)key;

    g_browser->GetHost()->SendKeyEvent(ev);
    return 0;
}

DLL_EXPORT double tinycef_char(double ch)
{
    if (!g_browser) return 0;

    CefKeyEvent ev;
    ev.type = KEYEVENT_CHAR;
    ev.windows_key_code = (int)ch;
    ev.character = (wchar_t)ch;

    g_browser->GetHost()->SendKeyEvent(ev);
    return 0;
}
