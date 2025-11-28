// tinycef.cpp
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <string>
#include <sstream>

#include "tinycef.h"
#include "tinycef_app.h"
#include "tinycef_client.h"
#include "tinycef_bridge.h"
#include "include/cef_app.h"
#include "include/cef_browser.h"
#include "include/cef_command_line.h"

// Helper para debug no DebugView
static void DebugLog(const char* message)
{
    OutputDebugStringA(message);
    OutputDebugStringA("\n");
}

static void DebugLogFormat(const char* format, ...)
{
    char buffer[512];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    DebugLog(buffer);
}

// Estado global
static CefRefPtr<TinyCEFClient> g_client;
static CefRefPtr<CefBrowser> g_browser;
static bool g_initialized = false;
static int g_width = 0;
static int g_height = 0;
static void* g_target_buffer = nullptr;  // Buffer de destino
static bool g_lmb_down = false;


extern "C"
{
    TINYCEF_API double tinycef_init(double width, double height)
    {
        DebugLog("[TinyCEF] tinycef_init - Iniciando...");

        if (g_initialized)
        {
            DebugLog("[TinyCEF] tinycef_init - Já inicializado, ignorando");
            return 1.0;
        }

        g_width = static_cast<int>(width);
        g_height = static_cast<int>(height);

        DebugLogFormat("[TinyCEF] tinycef_init - Dimensões: %dx%d", g_width, g_height);

        // Obter caminho da DLL (não do executável!)
        char dllPath[MAX_PATH];
        HMODULE hModule = NULL;

        // Pega o handle desta DLL
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCSTR)&tinycef_init,
            &hModule))
        {
            GetModuleFileNameA(hModule, dllPath, MAX_PATH);
        }
        else
        {
            // Fallback: tentar pegar pelo nome da DLL
            hModule = GetModuleHandleA("TinyCEF.dll");
            if (hModule)
            {
                GetModuleFileNameA(hModule, dllPath, MAX_PATH);
            }
            else
            {
                DebugLog("[TinyCEF] tinycef_init - ERRO: Não foi possível localizar a DLL!");
                return 0.0;
            }
        }

        std::string dllDir = dllPath;
        size_t lastSlash = dllDir.find_last_of("\\/");
        if (lastSlash != std::string::npos)
            dllDir = dllDir.substr(0, lastSlash);

        DebugLogFormat("[TinyCEF] tinycef_init - Diretório da DLL: %s", dllDir.c_str());

        // Caminho do subprocesso (mesma pasta da DLL)
        std::string subprocPath = dllDir + "\\TinyCEF-SP.exe";
        DebugLogFormat("[TinyCEF] tinycef_init - Subprocesso: %s", subprocPath.c_str());

        // Verificar se o subprocesso existe
        DWORD attrs = GetFileAttributesA(subprocPath.c_str());
        if (attrs == INVALID_FILE_ATTRIBUTES)
        {
            DebugLog("[TinyCEF] tinycef_init - ERRO: TinyCEF-SP.exe não encontrado!");
            return 0.0;
        }

        // Inicializar CEF
        CefMainArgs main_args(GetModuleHandle(nullptr));

        CefSettings settings;
        settings.no_sandbox = true;
        settings.windowless_rendering_enabled = true;
        settings.multi_threaded_message_loop = false;
        settings.log_severity = LOGSEVERITY_DISABLE;

        // Configurar subprocesso
        CefString(&settings.browser_subprocess_path).FromString(subprocPath);

        // Configurar cache (mesma pasta da DLL)
        std::string cachePath = dllDir + "\\cef_cache";
        CefString(&settings.cache_path).FromString(cachePath);

        DebugLog("[TinyCEF] tinycef_init - Criando TinyCEFApp...");
        CefRefPtr<TinyCEFApp> app = new TinyCEFApp();

        DebugLog("[TinyCEF] tinycef_init - Chamando CefInitialize...");
        if (!CefInitialize(main_args, settings, app, nullptr))
        {
            DebugLog("[TinyCEF] tinycef_init - ERRO: CefInitialize falhou!");
            return 0.0;
        }

        DebugLog("[TinyCEF] tinycef_init - CEF inicializado com sucesso");

        // Criar cliente
        DebugLog("[TinyCEF] tinycef_init - Criando TinyCEFClient...");
        g_client = new TinyCEFClient(g_width, g_height);

        // Configurar browser
        CefWindowInfo window_info;
        window_info.SetAsWindowless(nullptr);

        CefBrowserSettings browser_settings;
        browser_settings.windowless_frame_rate = 60;

        DebugLog("[TinyCEF] tinycef_init - Criando browser...");
        g_browser = CefBrowserHost::CreateBrowserSync(
            window_info,
            g_client,
            "about:blank",
            browser_settings,
            nullptr,
            nullptr
        );

        if (!g_browser)
        {
            DebugLog("[TinyCEF] tinycef_init - ERRO: Falha ao criar browser!");
            CefShutdown();
            return 0.0;
        }

        DebugLog("[TinyCEF] tinycef_init - Browser criado com sucesso");
        g_initialized = true;

        DebugLog("[TinyCEF] tinycef_init - Inicialização completa!");
        return 1.0;
    }

    TINYCEF_API double tinycef_load_url(const char* url)
    {
        DebugLogFormat("[TinyCEF] tinycef_load_url - URL: %s", url ? url : "(null)");

        if (!g_initialized || !g_browser)
        {
            DebugLog("[TinyCEF] tinycef_load_url - ERRO: CEF não inicializado");
            return 0.0;
        }

        if (!url || strlen(url) == 0)
        {
            DebugLog("[TinyCEF] tinycef_load_url - ERRO: URL inválida");
            return 0.0;
        }

        CefRefPtr<CefFrame> frame = g_browser->GetMainFrame();
        if (!frame)
        {
            DebugLog("[TinyCEF] tinycef_load_url - ERRO: Frame principal não disponível");
            return 0.0;
        }

        frame->LoadURL(url);
        DebugLog("[TinyCEF] tinycef_load_url - URL carregada com sucesso");
        return 1.0;
    }

    TINYCEF_API double tinycef_set_target_buffer(void* dst)
    {
        DebugLogFormat("[TinyCEF] tinycef_set_target_buffer - Buffer: %p", dst);

        if (!dst)
        {
            DebugLog("[TinyCEF] tinycef_set_target_buffer - AVISO: Buffer nulo!");
            g_target_buffer = nullptr;
            return 0.0;
        }

        g_target_buffer = dst;
        return 1.0;
    }

    TINYCEF_API double tinycef_copy_frame(double maxSize)
    {
        if (!g_initialized)
        {
            DebugLog("[TinyCEF] tinycef_copy_frame - ERRO: CEF não inicializado");
            return 0.0;
        }

        if (!g_target_buffer)
        {
            DebugLog("[TinyCEF] tinycef_copy_frame - ERRO: Buffer não configurado! Chame tinycef_set_target_buffer primeiro");
            return 0.0;
        }

        int copied = TinyCEFBridge_CopyFrame(static_cast<uint8_t*>(g_target_buffer), static_cast<size_t>(maxSize));

        if (copied)
        {
            DebugLog("[TinyCEF] tinycef_copy_frame - Frame copiado com sucesso");
        }

        return static_cast<double>(copied);
    }

    TINYCEF_API double tinycef_frame_ready()
    {
        if (!g_initialized)
            return 0.0;

        int ready = TinyCEFBridge_FrameReady();
        return static_cast<double>(ready);
    }

    TINYCEF_API double tinycef_do_message_loop_work()
    {
        if (!g_initialized)
            return 0.0;

        CefDoMessageLoopWork();
        return 1.0;
    }

    TINYCEF_API double tinycef_shutdown()
    {
        DebugLog("[TinyCEF] tinycef_shutdown - Iniciando shutdown...");

        if (!g_initialized)
        {
            DebugLog("[TinyCEF] tinycef_shutdown - CEF não estava inicializado");
            return 1.0;
        }

        if (g_browser)
        {
            DebugLog("[TinyCEF] tinycef_shutdown - Fechando browser...");
            CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
            if (host)
            {
                host->CloseBrowser(true);
            }
            g_browser = nullptr;
        }

        g_client = nullptr;
        g_target_buffer = nullptr;

        DebugLog("[TinyCEF] tinycef_shutdown - Chamando CefShutdown...");
        CefShutdown();

        g_initialized = false;
        DebugLog("[TinyCEF] tinycef_shutdown - Shutdown completo");
        return 1.0;
    }

    // Mouse events
    TINYCEF_API double tinycef_mouse_move(double x, double y)
    {
        if (!g_initialized || !g_browser)
            return 0.0;

        CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
        if (!host)
            return 0.0;

        CefMouseEvent mouse_event;
        mouse_event.x = static_cast<int>(x);
        mouse_event.y = static_cast<int>(y);
        mouse_event.modifiers = g_lmb_down ? EVENTFLAG_LEFT_MOUSE_BUTTON : 0;

        host->SendMouseMoveEvent(mouse_event, false);
        return 1.0;
    }


    TINYCEF_API double tinycef_mouse_down(double x, double y, double button)
    {
        if (!g_initialized || !g_browser)
            return 0.0;

        CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
        if (!host)
            return 0.0;

        g_lmb_down = (button == 1); // TRACK da tecla esquerda

        CefMouseEvent mouse_event;
        mouse_event.x = static_cast<int>(x);
        mouse_event.y = static_cast<int>(y);
        mouse_event.modifiers = EVENTFLAG_LEFT_MOUSE_BUTTON; // ESSENCIAL

        CefBrowserHost::MouseButtonType btn_type = MBT_LEFT;
        if (button == 2) btn_type = MBT_RIGHT;
        if (button == 3) btn_type = MBT_MIDDLE;

        host->SendMouseClickEvent(mouse_event, btn_type, false, 1);
        return 1.0;
    }


    TINYCEF_API double tinycef_mouse_up(double x, double y, double button)
    {
        if (!g_initialized || !g_browser)
            return 0.0;

        CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
        if (!host)
            return 0.0;

        g_lmb_down = false;

        CefMouseEvent mouse_event;
        mouse_event.x = static_cast<int>(x);
        mouse_event.y = static_cast<int>(y);
        mouse_event.modifiers = 0;

        CefBrowserHost::MouseButtonType btn_type = MBT_LEFT;
        if (button == 2) btn_type = MBT_RIGHT;
        if (button == 3) btn_type = MBT_MIDDLE;

        host->SendMouseClickEvent(mouse_event, btn_type, true, 1);
        return 1.0;
    }


    TINYCEF_API double tinycef_mouse_wheel(double x, double y, double delta)
    {
        if (!g_initialized || !g_browser)
            return 0.0;

        CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
        if (!host)
            return 0.0;

        CefMouseEvent mouse_event;
        mouse_event.x = static_cast<int>(x);
        mouse_event.y = static_cast<int>(y);
        mouse_event.modifiers = 0;

        host->SendMouseWheelEvent(mouse_event, 0, static_cast<int>(delta));
        return 1.0;
    }

    // Keyboard events
    TINYCEF_API double tinycef_key_down(double key)
    {
        if (!g_initialized || !g_browser)
            return 0.0;

        CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
        if (!host)
            return 0.0;

        int keyCode = static_cast<int>(key);

        CefKeyEvent key_event;
        key_event.windows_key_code = keyCode;
        key_event.native_key_code = keyCode;
        key_event.type = KEYEVENT_RAWKEYDOWN;
        key_event.modifiers = 0;

        // Detectar modificadores
        if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
            key_event.modifiers |= EVENTFLAG_SHIFT_DOWN;
        if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
            key_event.modifiers |= EVENTFLAG_CONTROL_DOWN;
        if (GetAsyncKeyState(VK_MENU) & 0x8000)  // Alt
            key_event.modifiers |= EVENTFLAG_ALT_DOWN;

        host->SendKeyEvent(key_event);

        /* Para teclas que geram caracteres, também enviar KEYEVENT_CHAR
        if (keyCode >= 32 && keyCode <= 126)
        {
            key_event.type = KEYEVENT_CHAR;
            host->SendKeyEvent(key_event);
        }*/

        return 1.0;
    }

    TINYCEF_API double tinycef_key_up(double key)
    {
        if (!g_initialized || !g_browser)
            return 0.0;

        CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
        if (!host)
            return 0.0;

        int keyCode = static_cast<int>(key);

        CefKeyEvent key_event;
        key_event.windows_key_code = keyCode;
        key_event.native_key_code = keyCode;
        key_event.type = KEYEVENT_KEYUP;
        key_event.modifiers = 0;

        // Detectar modificadores
        if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
            key_event.modifiers |= EVENTFLAG_SHIFT_DOWN;
        if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
            key_event.modifiers |= EVENTFLAG_CONTROL_DOWN;
        if (GetAsyncKeyState(VK_MENU) & 0x8000)
            key_event.modifiers |= EVENTFLAG_ALT_DOWN;

        host->SendKeyEvent(key_event);
        return 1.0;
    }

    TINYCEF_API double tinycef_char(double code)
    {
        if (!g_initialized || !g_browser)
            return 0.0;

        CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
        if (!host)
            return 0.0;

        int charCode = static_cast<int>(code);

        CefKeyEvent key_event;
        key_event.windows_key_code = charCode;
        key_event.native_key_code = charCode;
        key_event.type = KEYEVENT_CHAR;
        key_event.modifiers = 0;
        key_event.character = charCode;
        key_event.unmodified_character = charCode;

        // Detectar modificadores
        if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
            key_event.modifiers |= EVENTFLAG_SHIFT_DOWN;
        if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
            key_event.modifiers |= EVENTFLAG_CONTROL_DOWN;
        if (GetAsyncKeyState(VK_MENU) & 0x8000)
            key_event.modifiers |= EVENTFLAG_ALT_DOWN;

        host->SendKeyEvent(key_event);
        return 1.0;
    }
}