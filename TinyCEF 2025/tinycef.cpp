// tinycef.cpp - V2.0 MULTI-BROWSER
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <string>
#include <vector>
#include <atomic>
#include <functional>
#include <mutex>
#include <shlobj.h>
#include "tinycef.h"
#include "tinycef_slots.h"
#include "tinycef_app.h"
#include "tinycef_client.h"
#include "tinycef_bridge.h"
#include "include/cef_app.h"
#include "include/cef_browser.h"
#include "include/cef_command_line.h"
#include "include/cef_task.h"
#include "include/cef_request_context.h"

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

static std::string GetLocalAppDataPath()
{
    char path[MAX_PATH];
    HRESULT hr = SHGetFolderPathA(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, path);
    if (FAILED(hr)) return "";
    return std::string(path);
}

static void EnsureDirectoryExists(const std::string& dir)
{
    if (dir.empty()) return;
    CreateDirectoryA(dir.c_str(), nullptr);
}

// ═══════════════════════════════════════════════════════════════
// Global state
// ═══════════════════════════════════════════════════════════════
std::mutex g_state_mutex;
std::atomic<bool> g_cef_initialized(false);
std::atomic<bool> g_lmb_down(false);
static std::string g_dll_dir;
static std::string g_locale = "pt-BR";
static std::string g_user_data_path;
extern std::string g_ublock_extension_id;
extern std::string g_ublock_extension_id_source;

// Slot array
BrowserSlot g_slots[TINYCEF_MAX_BROWSERS];

// ═══════════════════════════════════════════════════════════════
// Helpers
// ═══════════════════════════════════════════════════════════════
namespace
{
    class UiTask : public CefTask
    {
    public:
        explicit UiTask(std::function<void()> task) : task_(std::move(task)) {}
        void Execute() override { task_(); }
    private:
        std::function<void()> task_;
        IMPLEMENT_REFCOUNTING(UiTask);
    };

    bool PostToUI(std::function<void()> task)
    {
        return CefPostTask(TID_UI, new UiTask(std::move(task)));
    }

    bool SlotValid(int slot)
    {
        return slot >= 0 && slot < TINYCEF_MAX_BROWSERS && g_slots[slot].active;
    }
}

// ═══════════════════════════════════════════════════════════════
// DLL Exports
// ═══════════════════════════════════════════════════════════════
extern "C"
{
    TINYCEF_API double tinycef_set_locale(const char* locale)
    {
        if (g_cef_initialized)
        {
            DebugLog("[TinyCEF] tinycef_set_locale - ERRO: CEF já inicializado!");
            return 0.0;
        }
        if (!locale || strlen(locale) == 0)
        {
            DebugLog("[TinyCEF] tinycef_set_locale - ERRO: Locale inválido");
            return 0.0;
        }
        g_locale = locale;
        DebugLogFormat("[TinyCEF] tinycef_set_locale - Locale: %s", g_locale.c_str());
        return 1.0;
    }

    TINYCEF_API double tinycef_init(double width, double height)
    {
        DebugLog("[TinyCEF] tinycef_init - Iniciando CEF runtime...");

        if (g_cef_initialized)
        {
            DebugLog("[TinyCEF] tinycef_init - CEF já inicializado!");
            return 1.0;
        }

        char dllPath[MAX_PATH];
        HMODULE hModule = NULL;

        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCSTR)&tinycef_init, &hModule))
        {
            GetModuleFileNameA(hModule, dllPath, MAX_PATH);
        }
        else
        {
            hModule = GetModuleHandleA("TinyCEF.dll");
            if (hModule)
                GetModuleFileNameA(hModule, dllPath, MAX_PATH);
            else
            {
                DebugLog("[TinyCEF] tinycef_init - ERRO: DLL não encontrada!");
                return 0.0;
            }
        }

        g_dll_dir = dllPath;
        size_t lastSlash = g_dll_dir.find_last_of("\\/");
        if (lastSlash != std::string::npos)
            g_dll_dir = g_dll_dir.substr(0, lastSlash);

        std::string subprocPath = g_dll_dir + "\\TinyCEF-SP.exe";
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
        std::string appdata = GetLocalAppDataPath();
        if (appdata.empty())
        {
            DebugLog("[TinyCEF] tinycef_init - ERRO: Não foi possivel obter LocalAppData.");
            return 0.0;
        }

        std::string cacheRoot = appdata + "\\TinyBox_OS\\TinyCEF";
        std::string cachePath = cacheRoot + "\\cache";
        EnsureDirectoryExists(cacheRoot);
        EnsureDirectoryExists(cachePath);

        g_user_data_path = cacheRoot;
        CefString(&settings.cache_path).FromString(cachePath);
        CefString(&settings.root_cache_path).FromString(cachePath);
        CefString(&settings.locale).FromString(g_locale);

        CefRefPtr<TinyCEFApp> app = new TinyCEFApp();
        if (!CefInitialize(main_args, settings, app, nullptr))
        {
            DebugLog("[TinyCEF] tinycef_init - ERRO: CefInitialize falhou!");
            return 0.0;
        }

        g_cef_initialized = true;

        // Inicializar bridges
        TinyCEFBridge_InitAll();

        // Criar o lock file
        std::string lockPath = appdata + "\\TinyBox_OS\\TinyCEF\\CEF";
        HANDLE hFile = CreateFileA(lockPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hFile != INVALID_HANDLE_VALUE) CloseHandle(hFile);

        DebugLog("[TinyCEF] tinycef_init - CEF runtime inicializado! (multi-browser v2.0)");
        return 1.0;
    }

    TINYCEF_API double tinycef_create_browser(double width, double height)
    {
        return tinycef_create_browser_url(width, height, "");
    }

    TINYCEF_API double tinycef_create_browser_url(double width, double height, const char* start_url)
    {
        DebugLog("[TinyCEF] tinycef_create_browser - Procurando slot livre...");

        if (!g_cef_initialized)
        {
            DebugLog("[TinyCEF] tinycef_create_browser - ERRO: CEF não inicializado!");
            return -1.0;
        }

        std::string initialUrl = (start_url && strlen(start_url) > 0) ? start_url : "about:blank";

        int slot = -1;
        for (int i = 0; i < TINYCEF_MAX_BROWSERS; i++)
        {
            if (!g_slots[i].active)
            {
                slot = i;
                break;
            }
        }

        if (slot < 0)
        {
            DebugLog("[TinyCEF] tinycef_create_browser - ERRO: Todos os slots ocupados!");
            return -1.0;
        }

        int w = static_cast<int>(width);
        int h = static_cast<int>(height);

        g_slots[slot].active = true;
        g_slots[slot].created = false;
        g_slots[slot].width = w;
        g_slots[slot].height = h;
        g_slots[slot].target_buffer = nullptr;

        {
            std::lock_guard<std::mutex> lock(g_slots[slot].mutex);
            g_slots[slot].current_url = initialUrl;
            g_slots[slot].current_title = "";
            g_slots[slot].url_changed = false;
            g_slots[slot].title_changed = false;
            g_slots[slot].can_go_back = false;
            g_slots[slot].can_go_forward = false;
            g_slots[slot].favicon_rgba.clear();
            g_slots[slot].favicon_w = 0;
            g_slots[slot].favicon_h = 0;
            g_slots[slot].favicon_changed = false;
        }

        // Determinar se precisa do contexto global (necessário para chrome-extension://)
        // URLs de extensão requerem o mesmo contexto onde a extensão foi carregada.
        // nullptr cria um contexto isolado que não enxerga extensões carregadas via --load-extension.
        bool needsGlobalContext = (initialUrl.find("chrome-extension://") == 0);

        bool posted = PostToUI([slot, w, h, initialUrl, needsGlobalContext]()
            {
                DebugLogFormat("[TinyCEF] Criando browser no slot %d (%dx%d) URL: %s (globalCtx: %s)",
                    slot, w, h, initialUrl.c_str(), needsGlobalContext ? "sim" : "não");

                g_slots[slot].client = new TinyCEFClient(w, h, slot);

                CefWindowInfo window_info;
                window_info.SetAsWindowless(nullptr);

                CefBrowserSettings browser_settings;
                browser_settings.windowless_frame_rate = 1000;

                CefRefPtr<CefRequestContext> ctx = needsGlobalContext
                    ? TinyCEF_GetExtensionContext()
                    : nullptr;

                if (needsGlobalContext && !ctx)
                {
                    DebugLog("[TinyCEF] AVISO: contexto de extensão não disponivel ainda, usando global como fallback");
                    ctx = CefRequestContext::GetGlobalContext();
                }

                CefBrowserHost::CreateBrowser(window_info, g_slots[slot].client, initialUrl,
                    browser_settings, nullptr, ctx);
            });

        if (!posted)
        {
            DebugLog("[TinyCEF] tinycef_create_browser - ERRO: Falha ao postar task");
            g_slots[slot].active = false;
            return -1.0;
        }

        DebugLogFormat("[TinyCEF] tinycef_create_browser - Slot %d alocado", slot);
        return static_cast<double>(slot);
    }

    TINYCEF_API double tinycef_close_browser(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot))
        {
            DebugLog("[TinyCEF] tinycef_close_browser - Slot inválido");
            return 1.0;
        }

        DebugLogFormat("[TinyCEF] tinycef_close_browser - Fechando slot %d...", slot);

        g_slots[slot].active = false;
        g_slots[slot].created = false;
        g_slots[slot].target_buffer = nullptr;

        PostToUI([slot]()
            {
                if (g_slots[slot].browser)
                {
                    CefRefPtr<CefBrowserHost> host = g_slots[slot].browser->GetHost();
                    if (host)
                        host->CloseBrowser(true);
                }
            });

        DebugLogFormat("[TinyCEF] tinycef_close_browser - Slot %d fechado", slot);
        return 1.0;
    }

    TINYCEF_API double tinycef_set_focus(double browser_id, double focused)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        bool set = (focused > 0.5);
        return PostToUI([slot, set]()
            {
                if (g_slots[slot].browser && g_slots[slot].browser->GetHost())
                {
                    g_slots[slot].browser->GetHost()->SetFocus(set);
                }
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_set_framerate(double browser_id, double fps)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot)) return 0.0;

        int target_fps = static_cast<int>(fps);

        return PostToUI([slot, target_fps]()
            {
                if (!g_slots[slot].browser) return;

                CefRefPtr<CefBrowserHost> host = g_slots[slot].browser->GetHost();
                if (host)
                {
                    host->SetWindowlessFrameRate(target_fps);
                    DebugLogFormat("[TinyCEF] Framerate definido no Slot %d FPS: %d", slot, target_fps);
                }
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_load_url(double browser_id, const char* url)
    {
        int slot = static_cast<int>(browser_id);
        DebugLogFormat("[TinyCEF] Carregando URL %d no Slot %s", slot, url ? url : "(null)");

        if (!SlotValid(slot) || !g_slots[slot].created.load())
        {
            DebugLogFormat("[TinyCEF] tinycef_load_url - Slot %d inválido ou não criado", slot);
            return 0.0;
        }

        if (!url || strlen(url) == 0)
        {
            DebugLog("[TinyCEF] tinycef_load_url - ERRO: URL inválida");
            return 0.0;
        }

        std::string target = url;
        bool posted = PostToUI([slot, target = std::move(target)]()
            {
                if (!g_slots[slot].browser) return;

                CefRefPtr<CefFrame> frame = g_slots[slot].browser->GetMainFrame();
                if (!frame)
                {
                    DebugLogFormat("[TinyCEF] tinycef_load_url - Slot %d Frame nao disponivel", slot);
                    return;
                }

                frame->LoadURL(target);
                DebugLogFormat("[TinyCEF] tinycef_load_url - Slot %d URL carregada", slot);
            });

        return posted ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_go_back(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        return PostToUI([slot]()
            {
                if (!g_slots[slot].browser) return;
                if (g_slots[slot].browser->CanGoBack())
                    g_slots[slot].browser->GoBack();
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_go_forward(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        return PostToUI([slot]()
            {
                if (!g_slots[slot].browser) return;
                if (g_slots[slot].browser->CanGoForward())
                    g_slots[slot].browser->GoForward();
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_can_go_back(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;
        return g_slots[slot].can_go_back.load() ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_can_go_forward(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;
        return g_slots[slot].can_go_forward.load() ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_reload(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        return PostToUI([slot]()
            {
                if (g_slots[slot].browser)
                    g_slots[slot].browser->Reload();
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_stop_load(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        return PostToUI([slot]()
            {
                if (g_slots[slot].browser)
                    g_slots[slot].browser->StopLoad();
            }) ? 1.0 : 0.0;
    }

    // ═══════════════════════════════════════════════════════════
    // Frame (per-slot bridge)
    // ═══════════════════════════════════════════════════════════
    TINYCEF_API double tinycef_set_target_buffer(double browser_id, void* dst)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot)) return 0.0;
        if (!dst)
        {
            g_slots[slot].target_buffer = nullptr;
            return 0.0;
        }
        g_slots[slot].target_buffer = dst;
        return 1.0;
    }

    TINYCEF_API double tinycef_copy_frame(double browser_id, double maxSize)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        void* buf = g_slots[slot].target_buffer;
        if (!buf) return 0.0;

        int copied = TinyCEFBridge_CopyFrame(slot,
            static_cast<uint8_t*>(buf),
            static_cast<size_t>(maxSize));

        return static_cast<double>(copied);
    }

    TINYCEF_API double tinycef_frame_ready(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;
        return static_cast<double>(TinyCEFBridge_FrameReady(slot));
    }

    TINYCEF_API double tinycef_do_message_loop_work()
    {
        return 1.0;
    }

    // ═══════════════════════════════════════════════════════════
    // State queries (per-slot)
    // ═══════════════════════════════════════════════════════════
    TINYCEF_API const char* tinycef_get_url(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot)) return "";

        static thread_local std::string url_copy;
        {
            std::lock_guard<std::mutex> lock(g_slots[slot].mutex);
            url_copy = g_slots[slot].current_url;
        }
        return url_copy.c_str();
    }

    TINYCEF_API const char* tinycef_get_title(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot)) return "";

        static thread_local std::string title_copy;
        {
            std::lock_guard<std::mutex> lock(g_slots[slot].mutex);
            title_copy = g_slots[slot].current_title;
        }
        return title_copy.c_str();
    }

    TINYCEF_API double tinycef_url_changed(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot)) return 0.0;

        std::lock_guard<std::mutex> lock(g_slots[slot].mutex);
        if (!g_slots[slot].url_changed) return 0.0;

        g_slots[slot].url_changed = false;
        return 1.0;
    }

    TINYCEF_API double tinycef_title_changed(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot)) return 0.0;

        std::lock_guard<std::mutex> lock(g_slots[slot].mutex);
        if (!g_slots[slot].title_changed) return 0.0;

        g_slots[slot].title_changed = false;
        return 1.0;
    }

    // ═══════════════════════════════════════════════════════════
    // Favicon (per-slot)
    // ═══════════════════════════════════════════════════════════
    TINYCEF_API double tinycef_favicon_changed(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot)) return 0.0;

        std::lock_guard<std::mutex> lock(g_slots[slot].mutex);
        if (!g_slots[slot].favicon_changed) return 0.0;

        g_slots[slot].favicon_changed = false;
        return 1.0;
    }

    TINYCEF_API double tinycef_get_favicon_width_px(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot)) return 0.0;

        std::lock_guard<std::mutex> lock(g_slots[slot].mutex);
        return static_cast<double>(g_slots[slot].favicon_w);
    }

    TINYCEF_API double tinycef_get_favicon_height_px(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot)) return 0.0;

        std::lock_guard<std::mutex> lock(g_slots[slot].mutex);
        return static_cast<double>(g_slots[slot].favicon_h);
    }

    TINYCEF_API double tinycef_get_favicon_rgba_size(double browser_id)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot)) return 0.0;

        std::lock_guard<std::mutex> lock(g_slots[slot].mutex);
        return static_cast<double>(g_slots[slot].favicon_rgba.size());
    }

    TINYCEF_API double tinycef_copy_favicon_rgba(double browser_id, void* dst, double maxSize)
    {
        if (!dst) return 0.0;

        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot)) return 0.0;

        std::lock_guard<std::mutex> lock(g_slots[slot].mutex);
        if (g_slots[slot].favicon_rgba.empty()) return 0.0;

        size_t size = g_slots[slot].favicon_rgba.size();
        size_t max = static_cast<size_t>(maxSize);
        if (size > max) return 0.0;

        memcpy(dst, g_slots[slot].favicon_rgba.data(), size);
        return static_cast<double>(size);
    }

    // ═══════════════════════════════════════════════════════════
    // Input (per-slot)
    // ═══════════════════════════════════════════════════════════
    TINYCEF_API double tinycef_mouse_move(double browser_id, double x, double y)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        const int ix = static_cast<int>(x);
        const int iy = static_cast<int>(y);
        const int modifiers = g_lmb_down ? EVENTFLAG_LEFT_MOUSE_BUTTON : 0;

        return PostToUI([slot, ix, iy, modifiers]()
            {
                if (!g_slots[slot].browser) return;

                CefRefPtr<CefBrowserHost> host = g_slots[slot].browser->GetHost();
                if (!host) return;

                CefMouseEvent mouse_event;
                mouse_event.x = ix;
                mouse_event.y = iy;
                mouse_event.modifiers = modifiers;

                host->SendMouseMoveEvent(mouse_event, false);
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_mouse_down(double browser_id, double x, double y, double button)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        const int ix = static_cast<int>(x);
        const int iy = static_cast<int>(y);
        const int btn = static_cast<int>(button);
        g_lmb_down = (btn == 1);

        return PostToUI([slot, ix, iy, btn]()
            {
                if (!g_slots[slot].browser) return;

                CefRefPtr<CefBrowserHost> host = g_slots[slot].browser->GetHost();
                if (!host) return;

                host->SetFocus(true);

                CefMouseEvent mouse_event;
                mouse_event.x = ix;
                mouse_event.y = iy;
                mouse_event.modifiers = EVENTFLAG_LEFT_MOUSE_BUTTON;

                CefBrowserHost::MouseButtonType btn_type = MBT_LEFT;
                if (btn == 2) btn_type = MBT_RIGHT;
                if (btn == 3) btn_type = MBT_MIDDLE;

                host->SendMouseClickEvent(mouse_event, btn_type, false, 1);
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_mouse_up(double browser_id, double x, double y, double button)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        const int ix = static_cast<int>(x);
        const int iy = static_cast<int>(y);
        const int btn = static_cast<int>(button);
        g_lmb_down = false;

        return PostToUI([slot, ix, iy, btn]()
            {
                if (!g_slots[slot].browser) return;

                CefRefPtr<CefBrowserHost> host = g_slots[slot].browser->GetHost();
                if (!host) return;

                CefMouseEvent mouse_event;
                mouse_event.x = ix;
                mouse_event.y = iy;
                mouse_event.modifiers = 0;

                CefBrowserHost::MouseButtonType btn_type = MBT_LEFT;
                if (btn == 2) btn_type = MBT_RIGHT;
                if (btn == 3) btn_type = MBT_MIDDLE;

                host->SendMouseClickEvent(mouse_event, btn_type, true, 1);
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_mouse_wheel(double browser_id, double x, double y, double delta)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        const int ix = static_cast<int>(x);
        const int iy = static_cast<int>(y);
        const int wheel_delta = static_cast<int>(delta);

        return PostToUI([slot, ix, iy, wheel_delta]()
            {
                if (!g_slots[slot].browser) return;

                CefRefPtr<CefBrowserHost> host = g_slots[slot].browser->GetHost();
                if (!host) return;

                CefMouseEvent mouse_event;
                mouse_event.x = ix;
                mouse_event.y = iy;
                mouse_event.modifiers = 0;

                host->SendMouseWheelEvent(mouse_event, 0, wheel_delta);
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_key_down(double browser_id, double key)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        int keyCode = static_cast<int>(key);

        CefKeyEvent key_event;
        key_event.windows_key_code = keyCode;
        key_event.native_key_code = keyCode;
        key_event.type = KEYEVENT_RAWKEYDOWN;
        key_event.modifiers = 0;

        if (GetAsyncKeyState(VK_SHIFT) & 0x8000) key_event.modifiers |= EVENTFLAG_SHIFT_DOWN;
        if (GetAsyncKeyState(VK_CONTROL) & 0x8000) key_event.modifiers |= EVENTFLAG_CONTROL_DOWN;
        if (GetAsyncKeyState(VK_MENU) & 0x8000) key_event.modifiers |= EVENTFLAG_ALT_DOWN;

        return PostToUI([slot, key_event]()
            {
                if (!g_slots[slot].browser) return;
                CefRefPtr<CefBrowserHost> host = g_slots[slot].browser->GetHost();
                if (host) host->SendKeyEvent(key_event);
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_key_up(double browser_id, double key)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        int keyCode = static_cast<int>(key);

        CefKeyEvent key_event;
        key_event.windows_key_code = keyCode;
        key_event.native_key_code = keyCode;
        key_event.type = KEYEVENT_KEYUP;
        key_event.modifiers = 0;

        if (GetAsyncKeyState(VK_SHIFT) & 0x8000) key_event.modifiers |= EVENTFLAG_SHIFT_DOWN;
        if (GetAsyncKeyState(VK_CONTROL) & 0x8000) key_event.modifiers |= EVENTFLAG_CONTROL_DOWN;
        if (GetAsyncKeyState(VK_MENU) & 0x8000) key_event.modifiers |= EVENTFLAG_ALT_DOWN;

        return PostToUI([slot, key_event]()
            {
                if (!g_slots[slot].browser) return;
                CefRefPtr<CefBrowserHost> host = g_slots[slot].browser->GetHost();
                if (host) host->SendKeyEvent(key_event);
            }) ? 1.0 : 0.0;
    }

    TINYCEF_API double tinycef_char(double browser_id, double code)
    {
        int slot = static_cast<int>(browser_id);
        if (!SlotValid(slot) || !g_slots[slot].created.load()) return 0.0;

        int charCode = static_cast<int>(code);

        CefKeyEvent key_event;
        key_event.windows_key_code = charCode;
        key_event.native_key_code = charCode;
        key_event.type = KEYEVENT_CHAR;
        key_event.modifiers = 0;
        key_event.character = charCode;
        key_event.unmodified_character = charCode;

        if (GetAsyncKeyState(VK_SHIFT) & 0x8000) key_event.modifiers |= EVENTFLAG_SHIFT_DOWN;
        if (GetAsyncKeyState(VK_CONTROL) & 0x8000) key_event.modifiers |= EVENTFLAG_CONTROL_DOWN;
        if (GetAsyncKeyState(VK_MENU) & 0x8000) key_event.modifiers |= EVENTFLAG_ALT_DOWN;

        return PostToUI([slot, key_event]()
            {
                if (!g_slots[slot].browser) return;
                CefRefPtr<CefBrowserHost> host = g_slots[slot].browser->GetHost();
                if (host) host->SendKeyEvent(key_event);
            }) ? 1.0 : 0.0;
    }

    // ═══════════════════════════════════════════════════════════
    // Shutdown
    // ═══════════════════════════════════════════════════════════
    TINYCEF_API double tinycef_shutdown()
    {
        DebugLog("[TinyCEF] tinycef_shutdown - Desligando CEF...");

        if (!g_cef_initialized)
        {
            DebugLog("[TinyCEF] tinycef_shutdown - CEF nao estava inicializado");
            return 1.0;
        }

        // Fechar todos os browsers
        for (int i = 0; i < TINYCEF_MAX_BROWSERS; i++)
        {
            if (g_slots[i].active && g_slots[i].browser)
            {
                PostToUI([i]()
                    {
                        if (g_slots[i].browser)
                        {
                            CefRefPtr<CefBrowserHost> host = g_slots[i].browser->GetHost();
                            if (host) host->CloseBrowser(true);
                        }
                    });
            }
        }

        DebugLog("[TinyCEF] tinycef_shutdown - Chamando CefShutdown...");
        CefShutdown();

        TinyCEFBridge_CleanupAll();

        // Resetar todos os slots
        for (int i = 0; i < TINYCEF_MAX_BROWSERS; i++)
        {
            g_slots[i].active = false;
            g_slots[i].created = false;
            g_slots[i].browser = nullptr;
            g_slots[i].client = nullptr;
            g_slots[i].target_buffer = nullptr;
        }

        g_cef_initialized = false;

        // Deletar lock file
        std::string appdata_sd = GetLocalAppDataPath();
        std::string lockPath_sd = appdata_sd + "\\TinyBox_OS\\TinyCEF\\CEF";
        DeleteFileA(lockPath_sd.c_str());

        DebugLog("[TinyCEF] tinycef_shutdown - Shutdown completo");
        return 1.0;
    }

    // ═══════════════════════════════════════════════════════════
    // Utilitarios
    // ═══════════════════════════════════════════════════════════
    TINYCEF_API const char* tinycef_get_ublock_url()
    {
        static thread_local std::string url;

        if (g_ublock_extension_id.empty())
        {
            DebugLog("[TinyCEF] tinycef_get_ublock_url - ID vazio, tentando deteccao lazy...");
            if (!g_user_data_path.empty())
            {
                DetectUBlockExtensionID(g_user_data_path, g_dll_dir);
            }
        }

        if (g_ublock_extension_id.empty())
        {
            url = "";
            DebugLog("[TinyCEF] tinycef_get_ublock_url - uBlock ainda nao carregou");
            return url.c_str();
        }

        // uBlock Origin Lite usa "dashboard.html" como options_page, não "options.html"
        url = "chrome-extension://" + g_ublock_extension_id + "/dashboard.html";
        DebugLogFormat("[TinyCEF] tinycef_get_ublock_url - %s", url.c_str());
        return url.c_str();
    }

    TINYCEF_API double tinycef_set_ublock_id(const char* id)
    {
        if (!id || strlen(id) == 0)
        {
            DebugLog("[TinyCEF] tinycef_set_ublock_id - ERRO: ID invalido");
            return 0.0;
        }

        g_ublock_extension_id = id;
        g_ublock_extension_id_source = "manual";

        std::string msg = "[TinyCEF] tinycef_set_ublock_id - ID definido manualmente: ";
        msg += id;
        DebugLog(msg.c_str());

        return 1.0;
    }

    TINYCEF_API double tinycef_refresh_ublock_id()
    {
        DebugLog("[TinyCEF] tinycef_refresh_ublock_id - Forcando re-deteccao...");

        if (g_user_data_path.empty())
        {
            DebugLog("[TinyCEF] tinycef_refresh_ublock_id - ERRO: user_data_path vazio");
            return 0.0;
        }

        ForceRedetectUBlockID(g_user_data_path, g_dll_dir);

        if (g_ublock_extension_id.empty())
        {
            DebugLog("[TinyCEF] tinycef_refresh_ublock_id - uBlock nao encontrado");
            return 0.0;
        }

        DebugLogFormat("[TinyCEF] tinycef_refresh_ublock_id - ID: %s (via %s)",
            g_ublock_extension_id.c_str(),
            g_ublock_extension_id_source.c_str());
        return 1.0;
    }

    TINYCEF_API const char* tinycef_get_ublock_id()
    {
        static thread_local std::string id_copy;
        id_copy = g_ublock_extension_id;
        return id_copy.c_str();
    }

    TINYCEF_API const char* tinycef_get_ublock_source()
    {
        static thread_local std::string source_copy;
        source_copy = g_ublock_extension_id_source;
        return source_copy.c_str();
    }
}