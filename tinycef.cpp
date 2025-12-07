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
static std::string g_locale = "pt-BR"; // Locale padrão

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

        // Definir locale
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

        return tinycef_create_browser(width, height);
    }

    TINYCEF_API double tinycef_reinit_with_locale(const char* locale, double width, double height)
    {
        DebugLogFormat("[TinyCEF] tinycef_reinit_with_locale - Novo locale: %s", locale ? locale : "(null)");

        if (!locale || strlen(locale) == 0)
        {
            DebugLog("[TinyCEF] tinycef_reinit_with_locale - ERRO: Locale inválido");
            return 0.0;
        }

        // Fechar browser se existir
        if (g_browser_created)
        {
            DebugLog("[TinyCEF] tinycef_reinit_with_locale - Fechando browser atual...");
            tinycef_close_browser();
        }

        // Fazer shutdown do CEF se já inicializado
        if (g_cef_initialized)
        {
            DebugLog("[TinyCEF] tinycef_reinit_with_locale - Fazendo shutdown do CEF...");
            CefShutdown();
            g_cef_initialized = false;
        }

        // Definir novo locale
        g_locale = locale;
        DebugLogFormat("[TinyCEF] tinycef_reinit_with_locale - Locale atualizado para: %s", g_locale.c_str());

        // Reinicializar CEF com novo locale
        DebugLog("[TinyCEF] tinycef_reinit_with_locale - Reinicializando CEF...");
        return tinycef_init(width, height);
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
        browser_settings.windowless_frame_rate = 60;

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
        if (!g_browser_created)
        {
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
        if (!g_browser_created)
            return 0.0;

        int ready = TinyCEFBridge_FrameReady();
        return static_cast<double>(ready);
    }

    TINYCEF_API double tinycef_do_message_loop_work()
    {
        if (!g_cef_initialized)
            return 0.0;

        CefDoMessageLoopWork();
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

        if (g_browser_created)
        {
            tinycef_close_browser();
        }

        DebugLog("[TinyCEF] tinycef_shutdown - Chamando CefShutdown...");
        CefShutdown();

        g_cef_initialized = false;
        DebugLog("[TinyCEF] tinycef_shutdown - Shutdown completo (CEF runtime desligado)");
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
        {
            return 0.0;
        }

        size_t size = g_favicon_data.size();
        size_t max = static_cast<size_t>(maxSize);

        if (size > max)
        {
            DebugLog("[TinyCEF] tinycef_copy_favicon - Buffer muito pequeno!");
            return 0.0;
        }

        memcpy(dst, g_favicon_data.data(), size);
        DebugLogFormat("[TinyCEF] tinycef_copy_favicon - %zu bytes copiados", size);
        return static_cast<double>(size);
    }
}