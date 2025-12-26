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
#include <vector>
#include <thread>
#include <atomic>

#include "tinycef.h"
#include "tinycef_app.h"
#include "tinycef_client.h"
#include "tinycef_bridge.h"
#include "include/cef_app.h"
#include "include/cef_browser.h"
#include "include/cef_command_line.h"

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

// Variáveis globais
std::string g_current_url;
std::string g_current_title;
bool g_url_changed;
bool g_title_changed;

static std::vector<uint8_t> g_favicon_data;
static int g_favicon_width = 0;
static int g_favicon_height = 0;
static bool g_favicon_changed = false;

static CefRefPtr<TinyCEFClient> g_client;
static CefRefPtr<CefBrowser> g_browser;
static bool g_cef_initialized = false;
static bool g_browser_created = false;
static int g_width = 0;
static int g_height = 0;
static void* g_target_buffer = nullptr;
static bool g_lmb_down = false;
static std::string g_dll_dir;
static std::string g_locale = "pt-BR";

// ========== NOVO: Message Loop Interno ==========
static std::atomic<bool> g_message_loop_running(false);
static std::thread g_message_loop_thread;

void InternalMessageLoop()
{
    DebugLog("[TinyCEF] InternalMessageLoop - Thread iniciada");

    while (g_message_loop_running)
    {
        if (g_cef_initialized)
        {
            CefDoMessageLoopWork();
        }

        // Sleep para não consumir 100% CPU
        // 16ms = ~60 FPS de processamento interno
        std::this_thread::sleep_for(std::chrono::milliseconds(8));
    }

    DebugLog("[TinyCEF] InternalMessageLoop - Thread finalizada");
}

extern "C"
{
    TINYCEF_API double tinycef_set_locale(const char* locale)
    {
        if (g_cef_initialized)
        {
            DebugLog("[TinyCEF] tinycef_set_locale - ERRO: CEF já inicializado! Chame esta função ANTES de tinycef_init");
            return 0.0;
        }

        if (!locale || strlen(locale) == 0)
        {
            DebugLog("[TinyCEF] tinycef_set_locale - ERRO: Locale inválido");
            return 0.0;
        }

        g_locale = locale;
        DebugLogFormat("[TinyCEF] tinycef_set_locale - Locale definido: %s", g_locale.c_str());
        return 1.0;
    }

    TINYCEF_API double tinycef_init(double width, double height)
    {
        DebugLog("[TinyCEF] tinycef_init - Iniciando CEF runtime...");

        if (g_cef_initialized)
        {
            DebugLog("[TinyCEF] tinycef_init - CEF já inicializado, apenas criando browser");
            return tinycef_create_browser(width, height);
        }

        g_width = static_cast<int>(width);
        g_height = static_cast<int>(height);

        DebugLogFormat("[TinyCEF] tinycef_init - Dimensões: %dx%d", g_width, g_height);

        char dllPath[MAX_PATH];
        HMODULE hModule = NULL;

        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCSTR)&tinycef_init,
            &hModule))
        {
            GetModuleFileNameA(hModule, dllPath, MAX_PATH);
        }
        else
        {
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

        g_dll_dir = dllPath;
        size_t lastSlash = g_dll_dir.find_last_of("\\/");
        if (lastSlash != std::string::npos)
            g_dll_dir = g_dll_dir.substr(0, lastSlash);

        DebugLogFormat("[TinyCEF] tinycef_init - Diretório da DLL: %s", g_dll_dir.c_str());

        std::string subprocPath = g_dll_dir + "\\TinyCEF-SP.exe";
        DebugLogFormat("[TinyCEF] tinycef_init - Subprocesso: %s", subprocPath.c_str());

        DWORD attrs = GetFileAttributesA(subprocPath.c_str());
        if (attrs == INVALID_FILE_ATTRIBUTES)
        {
            DebugLog("[TinyCEF] tinycef_init - ERRO: TinyCEF-SP.exe não encontrado!");
            return 0.0;
        }

        CefMainArgs main_args(GetModuleHandle(nullptr));

        CefSettings settings;
        settings.no_sandbox = true;
        settings.windowless_rendering_enabled = true;
        settings.multi_threaded_message_loop = false;
        settings.log_severity = LOGSEVERITY_DISABLE;

        CefString(&settings.browser_subprocess_path).FromString(subprocPath);

        std::string cachePath = g_dll_dir + "\\cef_cache";
        CefString(&settings.cache_path).FromString(cachePath);

        CefString(&settings.locale).FromString(g_locale);
        DebugLogFormat("[TinyCEF] tinycef_init - Usando locale: %s", g_locale.c_str());

        DebugLog("[TinyCEF] tinycef_init - Criando TinyCEFApp...");
        CefRefPtr<TinyCEFApp> app = new TinyCEFApp();

        DebugLog("[TinyCEF] tinycef_init - Chamando CefInitialize...");
        if (!CefInitialize(main_args, settings, app, nullptr))
        {
            DebugLog("[TinyCEF] tinycef_init - ERRO: CefInitialize falhou!");
            return 0.0;
        }

        g_cef_initialized = true;
        DebugLog("[TinyCEF] tinycef_init - CEF runtime inicializado!");

        // ========== NOVO: Iniciar message loop interno ==========
        DebugLog("[TinyCEF] tinycef_init - Iniciando message loop interno...");
        g_message_loop_running = true;
        g_message_loop_thread = std::thread(InternalMessageLoop);

        return tinycef_create_browser(width, height);
    }

    TINYCEF_API double tinycef_create_browser(double width, double height)
    {
        DebugLog("[TinyCEF] tinycef_create_browser - Criando novo browser...");

        if (!g_cef_initialized)
        {
            DebugLog("[TinyCEF] tinycef_create_browser - ERRO: CEF não inicializado! Chame tinycef_init primeiro");
            return 0.0;
        }

        if (g_browser_created)
        {
            DebugLog("[TinyCEF] tinycef_create_browser - AVISO: Browser já existe! Fechando anterior...");
            tinycef_close_browser();
        }

        g_width = static_cast<int>(width);
        g_height = static_cast<int>(height);

        DebugLogFormat("[TinyCEF] tinycef_create_browser - Dimensões: %dx%d", g_width, g_height);

        DebugLog("[TinyCEF] tinycef_create_browser - Criando TinyCEFClient...");
        g_client = new TinyCEFClient(g_width, g_height);

        CefWindowInfo window_info;
        window_info.SetAsWindowless(nullptr);

        CefBrowserSettings browser_settings;
        browser_settings.windowless_frame_rate = 120; // Padrão 120fps

        DebugLog("[TinyCEF] tinycef_create_browser - Criando browser...");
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
            DebugLog("[TinyCEF] tinycef_create_browser - ERRO: Falha ao criar browser!");
            return 0.0;
        }

        g_browser_created = true;
        DebugLog("[TinyCEF] tinycef_create_browser - Browser criado com sucesso!");
        return 1.0;
    }

    TINYCEF_API double tinycef_close_browser()
    {
        DebugLog("[TinyCEF] tinycef_close_browser - Fechando browser...");

        if (!g_browser_created)
        {
            DebugLog("[TinyCEF] tinycef_close_browser - Nenhum browser ativo");
            return 1.0;
        }

        if (g_browser)
        {
            CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
            if (host)
            {
                host->CloseBrowser(true);
            }
            g_browser = nullptr;
        }

        g_client = nullptr;
        g_target_buffer = nullptr;
        g_browser_created = false;

        DebugLog("[TinyCEF] tinycef_close_browser - Browser fechado (CEF runtime mantido)");
        return 1.0;
    }

    // ========== NOVO: Controle de FPS ==========

    TINYCEF_API double tinycef_set_framerate(double fps)
    {
        if (!g_browser_created || !g_browser)
        {
            DebugLog("[TinyCEF] tinycef_set_framerate - ERRO: Browser não criado");
            return 0.0;
        }

        int target_fps = static_cast<int>(fps);

        // Limitar entre 30 e 240 fps para segurança
        if (target_fps < 30) target_fps = 30;
        if (target_fps > 240) target_fps = 240;

        CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
        if (host)
        {
            host->SetWindowlessFrameRate(target_fps);
            DebugLogFormat("[TinyCEF] tinycef_set_framerate - FPS definido: %d", target_fps);
            return 1.0;
        }

        return 0.0;
    }

    TINYCEF_API double tinycef_load_url(const char* url)
    {
        DebugLogFormat("[TinyCEF] tinycef_load_url - URL: %s", url ? url : "(null)");

        if (!g_browser_created || !g_browser)
        {
            DebugLog("[TinyCEF] tinycef_load_url - ERRO: Browser não criado");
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

    // Navegação
    TINYCEF_API double tinycef_go_back()
    {
        if (!g_browser_created || !g_browser)
            return 0.0;

        if (g_browser->CanGoBack())
        {
            g_browser->GoBack();
            return 1.0;
        }
        return 0.0;
    }

    TINYCEF_API double tinycef_go_forward()
    {
        if (!g_browser_created || !g_browser)
            return 0.0;

        if (g_browser->CanGoForward())
        {
            g_browser->GoForward();
            return 1.0;
        }
        return 0.0;
    }

    TINYCEF_API double tinycef_can_go_back()
    {
        if (!g_browser_created || !g_browser)
            return 0.0;
        return g_browser->CanGoBack() ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_can_go_forward()
    {
        if (!g_browser_created || !g_browser)
            return 0.0;
        return g_browser->CanGoForward() ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_reload()
    {
        if (!g_browser_created || !g_browser)
            return 0.0;
        g_browser->Reload();
        return 1.0;
    }

    TINYCEF_API double tinycef_stop_load()
    {
        if (!g_browser_created || !g_browser)
            return 0.0;
        g_browser->StopLoad();
        return 1.0;
    }

    TINYCEF_API double tinycef_set_target_buffer(void* dst)
    {
        if (!dst)
        {
            g_target_buffer = nullptr;
            return 0.0;
        }
        g_target_buffer = dst;
        return 1.0;
    }

    TINYCEF_API double tinycef_copy_frame(double maxSize)
    {
        if (!g_browser_created || !g_target_buffer)
            return 0.0;

        int copied = TinyCEFBridge_CopyFrame(static_cast<uint8_t*>(g_target_buffer), static_cast<size_t>(maxSize));
        return static_cast<double>(copied);
    }

    TINYCEF_API double tinycef_frame_ready()
    {
        if (!g_browser_created)
            return 0.0;
        return static_cast<double>(TinyCEFBridge_FrameReady());
    }

    TINYCEF_API double tinycef_do_message_loop_work()
    {
        // OBSOLETO: Agora é feito internamente pela thread
        // Manter para compatibilidade, mas não faz nada
        return 1.0;
    }

    TINYCEF_API double tinycef_shutdown()
    {
        DebugLog("[TinyCEF] tinycef_shutdown - Shutdown COMPLETO do CEF...");

        if (!g_cef_initialized)
        {
            DebugLog("[TinyCEF] tinycef_shutdown - CEF não estava inicializado");
            return 1.0;
        }

        // Parar message loop interno
        if (g_message_loop_running)
        {
            DebugLog("[TinyCEF] tinycef_shutdown - Parando message loop interno...");
            g_message_loop_running = false;

            if (g_message_loop_thread.joinable())
            {
                g_message_loop_thread.join();
            }
        }

        if (g_browser_created)
        {
            tinycef_close_browser();
        }

        DebugLog("[TinyCEF] tinycef_shutdown - Chamando CefShutdown...");
        CefShutdown();

        g_cef_initialized = false;
        DebugLog("[TinyCEF] tinycef_shutdown - Shutdown completo");
        return 1.0;
    }

    // Mouse events
    TINYCEF_API double tinycef_mouse_move(double x, double y)
    {
        if (!g_browser_created || !g_browser)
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
        if (!g_browser_created || !g_browser)
            return 0.0;

        CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
        if (!host)
            return 0.0;

        g_lmb_down = (button == 1);

        CefMouseEvent mouse_event;
        mouse_event.x = static_cast<int>(x);
        mouse_event.y = static_cast<int>(y);
        mouse_event.modifiers = EVENTFLAG_LEFT_MOUSE_BUTTON;

        CefBrowserHost::MouseButtonType btn_type = MBT_LEFT;
        if (button == 2) btn_type = MBT_RIGHT;
        if (button == 3) btn_type = MBT_MIDDLE;

        host->SendMouseClickEvent(mouse_event, btn_type, false, 1);
        return 1.0;
    }

    TINYCEF_API double tinycef_mouse_up(double x, double y, double button)
    {
        if (!g_browser_created || !g_browser)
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
        if (!g_browser_created || !g_browser)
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
        if (!g_browser_created || !g_browser)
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

        if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
            key_event.modifiers |= EVENTFLAG_SHIFT_DOWN;
        if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
            key_event.modifiers |= EVENTFLAG_CONTROL_DOWN;
        if (GetAsyncKeyState(VK_MENU) & 0x8000)
            key_event.modifiers |= EVENTFLAG_ALT_DOWN;

        host->SendKeyEvent(key_event);
        return 1.0;
    }

    TINYCEF_API double tinycef_key_up(double key)
    {
        if (!g_browser_created || !g_browser)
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
        if (!g_browser_created || !g_browser)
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

        if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
            key_event.modifiers |= EVENTFLAG_SHIFT_DOWN;
        if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
            key_event.modifiers |= EVENTFLAG_CONTROL_DOWN;
        if (GetAsyncKeyState(VK_MENU) & 0x8000)
            key_event.modifiers |= EVENTFLAG_ALT_DOWN;

        host->SendKeyEvent(key_event);
        return 1.0;
    }

    // URL e Título
    TINYCEF_API const char* tinycef_get_url()
    {
        return g_current_url.c_str();
    }

    TINYCEF_API const char* tinycef_get_title()
    {
        return g_current_title.c_str();
    }

    TINYCEF_API double tinycef_url_changed()
    {
        if (g_url_changed)
        {
            g_url_changed = false;
            return 1.0;
        }
        return 0.0;
    }

    TINYCEF_API double tinycef_title_changed()
    {
        if (g_title_changed)
        {
            g_title_changed = false;
            return 1.0;
        }
        return 0.0;
    }

    // Favicon
    TINYCEF_API double tinycef_favicon_changed()
    {
        if (g_favicon_changed)
        {
            g_favicon_changed = false;
            return 1.0;
        }
        return 0.0;
    }

    TINYCEF_API double tinycef_get_favicon_size()
    {
        return static_cast<double>(g_favicon_data.size());
    }

    TINYCEF_API double tinycef_copy_favicon(void* dst, double maxSize)
    {
        if (!dst || g_favicon_data.empty())
            return 0.0;

        size_t size = g_favicon_data.size();
        size_t max = static_cast<size_t>(maxSize);

        if (size > max)
            return 0.0;

        memcpy(dst, g_favicon_data.data(), size);
        return static_cast<double>(size);
    }
}