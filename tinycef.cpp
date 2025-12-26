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
#include <atomic>
#include <functional>
#include <mutex>
#include <cstdint>

#include "tinycef.h"
#include "tinycef_app.h"
#include "tinycef_client.h"
#include "tinycef_bridge.h"
#include "include/cef_app.h"
#include "include/cef_browser.h"
#include "include/cef_command_line.h"
#include "include/cef_task.h"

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
std::mutex g_state_mutex;
std::string g_current_url;
std::string g_current_title;
bool g_url_changed = false;
bool g_title_changed = false;

std::vector<uint8_t> g_favicon_data;
std::vector<uint8_t> g_favicon_rgba_data;
int g_favicon_width = 0;
int g_favicon_height = 0;
bool g_favicon_changed = false;

CefRefPtr<TinyCEFClient> g_client;
CefRefPtr<CefBrowser> g_browser;
std::atomic<bool> g_cef_initialized(false);
std::atomic<bool> g_browser_created(false);
std::atomic<bool> g_can_go_back(false);
std::atomic<bool> g_can_go_forward(false);
static int g_width = 0;
static int g_height = 0;
static void* g_target_buffer = nullptr;
std::atomic<bool> g_lmb_down(false);
static std::string g_dll_dir;
static std::string g_locale = "pt-BR";
static bool ParsePtr(const char* s, void** out_ptr)
{
    if (!out_ptr)
        return false;

    *out_ptr = nullptr;

    if (!s || !s[0])
        return false;

    // Aceita decimal "123456" ou hex "0x7FF..."
    char* end = nullptr;
    unsigned long long v = strtoull(s, &end, 0);
    if (end == s)
        return false;

    *out_ptr = reinterpret_cast<void*>(static_cast<uintptr_t>(v));
    return (*out_ptr != nullptr);
}

namespace
{
    class UiTask : public CefTask
    {
    public:
        explicit UiTask(std::function<void()> task)
            : task_(std::move(task))
        {
        }

        void Execute() override
        {
            task_();
        }

    private:
        std::function<void()> task_;
        IMPLEMENT_REFCOUNTING(UiTask);
    };

    bool PostToUI(std::function<void()> task)
    {
        return CefPostTask(TID_UI, new UiTask(std::move(task)));
    }

    void ResetNavigationState()
    {
        g_can_go_back = false;
        g_can_go_forward = false;
    }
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
        settings.multi_threaded_message_loop = true;
        settings.external_message_pump = false;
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
        bool posted = PostToUI([width = g_width, height = g_height]()
            {
                if (g_browser)
                {
                    CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
                    if (host)
                    {
                        host->CloseBrowser(true);
                    }
                    g_browser = nullptr;
                    g_browser_created = false;
                    ResetNavigationState();
                }

                g_client = new TinyCEFClient(width, height);

                CefWindowInfo window_info;
                window_info.SetAsWindowless(nullptr);

                CefBrowserSettings browser_settings;
                browser_settings.windowless_frame_rate = 120; // Padrão 120fps

                DebugLog("[TinyCEF] tinycef_create_browser - Criando browser...");
                CefBrowserHost::CreateBrowser(
                    window_info,
                    g_client,
                    "about:blank",
                    browser_settings,
                    nullptr,
                    nullptr
                );
            });

        return posted ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_close_browser()
    {
        DebugLog("[TinyCEF] tinycef_close_browser - Fechando browser...");

        if (!g_browser_created)
        {
            DebugLog("[TinyCEF] tinycef_close_browser - Nenhum browser ativo");
            return 1.0;
        }

        g_browser_created = false;
        ResetNavigationState();

        PostToUI([]()
            {
                if (g_browser)
                {
                    CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
                    if (host)
                    {
                        host->CloseBrowser(true);
                    }
                }

                g_browser = nullptr;
                g_client = nullptr;
                g_browser_created = false;
                ResetNavigationState();
                TinyCEFBridge_Cleanup();
            });

        g_target_buffer = nullptr;

        DebugLog("[TinyCEF] tinycef_close_browser - Browser fechado (CEF runtime mantido)");
        return 1.0;
    }

    // ========== NOVO: Controle de FPS ==========

    TINYCEF_API double tinycef_set_framerate(double fps)
    {
        if (!g_browser_created)
        {
            DebugLog("[TinyCEF] tinycef_set_framerate - ERRO: Browser não criado");
            return 0.0;
        }

        int target_fps = static_cast<int>(fps);

        // Limitar entre 30 e 240 fps para segurança
        if (target_fps < 30) target_fps = 30;
        if (target_fps > 240) target_fps = 240;

        bool posted = PostToUI([target_fps]()
            {
                if (!g_browser)
                    return;

                CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
                if (host)
                {
                    host->SetWindowlessFrameRate(target_fps);
                    DebugLogFormat("[TinyCEF] tinycef_set_framerate - FPS definido: %d", target_fps);
                }
            });

        return posted ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_load_url(const char* url)
    {
        DebugLogFormat("[TinyCEF] tinycef_load_url - URL: %s", url ? url : "(null)");

        if (!g_browser_created)
        {
            DebugLog("[TinyCEF] tinycef_load_url - ERRO: Browser não criado");
            return 0.0;
        }

        if (!url || strlen(url) == 0)
        {
            DebugLog("[TinyCEF] tinycef_load_url - ERRO: URL inválida");
            return 0.0;
        }

        std::string target = url;
        bool posted = PostToUI([target = std::move(target)]()
            {
                if (!g_browser)
                    return;

                CefRefPtr<CefFrame> frame = g_browser->GetMainFrame();
                if (!frame)
                {
                    DebugLog("[TinyCEF] tinycef_load_url - ERRO: Frame principal não disponível");
                    return;
                }

                frame->LoadURL(target);
                DebugLog("[TinyCEF] tinycef_load_url - URL carregada com sucesso");
            });

        return posted ? 1.0 : 0.0;
    }

    // Navegação
    TINYCEF_API double tinycef_go_back()
    {
        if (!g_browser_created)
            return 0.0;

        return PostToUI([]()
            {
                if (!g_browser)
                    return;

                if (g_browser->CanGoBack())
                {
                    g_browser->GoBack();
                }
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_go_forward()
    {
        if (!g_browser_created)
            return 0.0;

        return PostToUI([]()
            {
                if (!g_browser)
                    return;

                if (g_browser->CanGoForward())
                {
                    g_browser->GoForward();
                }
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_can_go_back()
    {
        if (!g_browser_created)
            return 0.0;

        return g_can_go_back.load() ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_can_go_forward()
    {
        if (!g_browser_created)
            return 0.0;

        return g_can_go_forward.load() ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_reload()
    {
        if (!g_browser_created)
            return 0.0;
        return PostToUI([]()
            {
                if (g_browser)
                    g_browser->Reload();
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_stop_load()
    {
        if (!g_browser_created)
            return 0.0;
        return PostToUI([]()
            {
                if (g_browser)
                    g_browser->StopLoad();
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_set_target_buffer(const char* dst_ptr)
    {
        void* ptr = nullptr;
        if (!ParsePtr(dst_ptr, &ptr))
        {
            g_target_buffer = nullptr;
            return 0.0;
        }

        g_target_buffer = ptr;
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
        // OBSOLETO: O loop de mensagens é gerenciado internamente pelo CEF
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
        if (!g_browser_created)
            return 0.0;

        const int ix = static_cast<int>(x);
        const int iy = static_cast<int>(y);
        const int modifiers = g_lmb_down ? EVENTFLAG_LEFT_MOUSE_BUTTON : 0;

        return PostToUI([ix, iy, modifiers]()
            {
                if (!g_browser)
                    return;

                CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
                if (!host)
                    return;

                CefMouseEvent mouse_event;
                mouse_event.x = ix;
                mouse_event.y = iy;
                mouse_event.modifiers = modifiers;

                host->SendMouseMoveEvent(mouse_event, false);
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_mouse_down(double x, double y, double button)
    {
        if (!g_browser_created)
            return 0.0;

        const int ix = static_cast<int>(x);
        const int iy = static_cast<int>(y);
        const int btn = static_cast<int>(button);
        g_lmb_down = (btn == 1);

        int modifiers = 0;
        CefBrowserHost::MouseButtonType btn_type = MBT_LEFT;
        if (btn == 1)
        {
            modifiers = EVENTFLAG_LEFT_MOUSE_BUTTON;
            btn_type = MBT_LEFT;
        }
        else if (btn == 2)
        {
            modifiers = EVENTFLAG_RIGHT_MOUSE_BUTTON;
            btn_type = MBT_RIGHT;
        }
        else if (btn == 3)
        {
            modifiers = EVENTFLAG_MIDDLE_MOUSE_BUTTON;
            btn_type = MBT_MIDDLE;
        }

        return PostToUI([ix, iy, btn_type, modifiers]()
            {
                if (!g_browser)
                    return;

                CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
                if (!host)
                    return;

                CefMouseEvent mouse_event;
                mouse_event.x = ix;
                mouse_event.y = iy;
                mouse_event.modifiers = modifiers;

                host->SendMouseClickEvent(mouse_event, btn_type, false, 1);
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_mouse_up(double x, double y, double button)
    {
        if (!g_browser_created)
            return 0.0;

        const int ix = static_cast<int>(x);
        const int iy = static_cast<int>(y);
        const int btn = static_cast<int>(button);
        g_lmb_down = (btn == 1) ? false : g_lmb_down.load();

        int modifiers = 0;
        CefBrowserHost::MouseButtonType btn_type = MBT_LEFT;
        if (btn == 1)
        {
            modifiers = EVENTFLAG_LEFT_MOUSE_BUTTON;
            btn_type = MBT_LEFT;
        }
        else if (btn == 2)
        {
            modifiers = EVENTFLAG_RIGHT_MOUSE_BUTTON;
            btn_type = MBT_RIGHT;
        }
        else if (btn == 3)
        {
            modifiers = EVENTFLAG_MIDDLE_MOUSE_BUTTON;
            btn_type = MBT_MIDDLE;
        }

        return PostToUI([ix, iy, btn_type, modifiers]()
            {
                if (!g_browser)
                    return;

                CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
                if (!host)
                    return;

                CefMouseEvent mouse_event;
                mouse_event.x = ix;
                mouse_event.y = iy;
                mouse_event.modifiers = modifiers;

                host->SendMouseClickEvent(mouse_event, btn_type, true, 1);
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_mouse_wheel(double x, double y, double delta)
    {
        if (!g_browser_created)
            return 0.0;

        const int ix = static_cast<int>(x);
        const int iy = static_cast<int>(y);
        const int wheel_delta = static_cast<int>(delta);

        return PostToUI([ix, iy, wheel_delta]()
            {
                if (!g_browser)
                    return;

                CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
                if (!host)
                    return;

                CefMouseEvent mouse_event;
                mouse_event.x = ix;
                mouse_event.y = iy;
                mouse_event.modifiers = 0;

                host->SendMouseWheelEvent(mouse_event, 0, wheel_delta);
            }) ? 1.0 : 0.0;
    }

    // Keyboard events
    TINYCEF_API double tinycef_key_down(double key)
    {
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

        if (!g_browser_created)
            return 0.0;

        return PostToUI([key_event]()
            {
                if (!g_browser)
                    return;

                CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
                if (host)
                    host->SendKeyEvent(key_event);
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_key_up(double key)
    {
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

        if (!g_browser_created)
            return 0.0;

        return PostToUI([key_event]()
            {
                if (!g_browser)
                    return;

                CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
                if (host)
                    host->SendKeyEvent(key_event);
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_char(double code)
    {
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

        if (!g_browser_created)
            return 0.0;

        return PostToUI([key_event]()
            {
                if (!g_browser)
                    return;

                CefRefPtr<CefBrowserHost> host = g_browser->GetHost();
                if (host)
                    host->SendKeyEvent(key_event);
            }) ? 1.0 : 0.0;
    }

    // URL e Título
    TINYCEF_API const char* tinycef_get_url()
    {
        static thread_local std::string url_copy;
        std::lock_guard<std::mutex> lock(g_state_mutex);
        url_copy = g_current_url;
        return url_copy.c_str();
    }

    TINYCEF_API const char* tinycef_get_title()
    {
        static thread_local std::string title_copy;
        std::lock_guard<std::mutex> lock(g_state_mutex);
        title_copy = g_current_title;
        return title_copy.c_str();
    }

    TINYCEF_API double tinycef_url_changed()
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        if (!g_url_changed)
            return 0.0;

        g_url_changed = false;
        return 1.0;
    }

    TINYCEF_API double tinycef_title_changed()
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        if (!g_title_changed)
            return 0.0;

        g_title_changed = false;
        return 1.0;
    }

    // Favicon
    TINYCEF_API double tinycef_favicon_changed()
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        if (!g_favicon_changed)
            return 0.0;

        g_favicon_changed = false;
        return 1.0;
    }

    TINYCEF_API double tinycef_get_favicon_size()
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        return static_cast<double>(g_favicon_data.size());
    }

    TINYCEF_API double tinycef_get_favicon_width_px()
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        return static_cast<double>(g_favicon_width);
    }

    TINYCEF_API double tinycef_get_favicon_height_px()
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        return static_cast<double>(g_favicon_height);
    }

    TINYCEF_API double tinycef_get_favicon_rgba_size()
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        return static_cast<double>(g_favicon_rgba_data.size());
    }

    TINYCEF_API double tinycef_copy_favicon(const char* dst_ptr, double maxSize)
    {
        void* dst = nullptr;
        if (!ParsePtr(dst_ptr, &dst))
            return 0.0;

        std::lock_guard<std::mutex> lock(g_state_mutex);
        if (g_favicon_data.empty())
            return 0.0;

        size_t size = g_favicon_data.size();
        size_t max = static_cast<size_t>(maxSize);
        if (size > max)
            return 0.0;

        memcpy(dst, g_favicon_data.data(), size);
        return static_cast<double>(size);
    }

    TINYCEF_API double tinycef_copy_favicon_rgba(const char* dst_ptr, double maxSize)
    {
        void* dst = nullptr;
        if (!ParsePtr(dst_ptr, &dst))
            return 0.0;

        std::lock_guard<std::mutex> lock(g_state_mutex);
        if (g_favicon_rgba_data.empty())
            return 0.0;

        size_t size = g_favicon_rgba_data.size();
        size_t max = static_cast<size_t>(maxSize);
        if (size > max)
            return 0.0;

        memcpy(dst, g_favicon_rgba_data.data(), size);
        return static_cast<double>(size);
    }
}