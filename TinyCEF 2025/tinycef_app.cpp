// tinycef_app.cpp
#include "tinycef_app.h"
#include "tinycef_paths.h"
#include "include/cef_command_line.h"
#include "include/cef_v8.h"
#include <string>
#include <cstdarg>
#include <cstdio>
#include <Windows.h>
#include <cef_browser.h>
#include <cef_browser_process_handler.h>
#include <cef_frame.h>
#include <cef_process_message.h>
#include <cef_render_process_handler.h>
#include <cef_scheme.h>
#include <internal/cef_ptr.h>
#include <internal/cef_string.h>
#include <internal/cef_types.h>
#include <base/cef_scoped_refptr.h>
#include <internal/cef_string_wrappers.h>

#pragma comment(lib, "shlwapi.lib")

// ===============================================================
// Globals compartilhados
// ===============================================================
std::string g_extension_dir = "";

// ===============================================================
// Helpers de logging (single-line)
// ===============================================================
static void LogDebug(const char* msg)
{
    OutputDebugStringA(msg);
    OutputDebugStringA("\n");
}

static void LogDebugFormat(const char* format, ...)
{
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    LogDebug(buffer);
}

// ===============================================================
// TinyCEFApp
// ===============================================================
void TinyCEFApp::OnRegisterCustomSchemes(CefRawPtr<CefSchemeRegistrar> registrar)
{
    registrar->AddCustomScheme("chrome-extension",
        CEF_SCHEME_OPTION_STANDARD |
        CEF_SCHEME_OPTION_LOCAL |
        CEF_SCHEME_OPTION_SECURE |
        CEF_SCHEME_OPTION_CORS_ENABLED |
        CEF_SCHEME_OPTION_FETCH_ENABLED);
}

void TinyCEFApp::OnBeforeCommandLineProcessing(
    const CefString& process_type,
    CefRefPtr<CefCommandLine> command_line)
{
    // ============================================================
    // CORE: CARET & INPUT
    // ============================================================
    command_line->AppendSwitch("enable-caret-browsing");
    command_line->AppendSwitchWithValue("enable-blink-features", "FocuslessSpatialNavigation");
    command_line->AppendSwitch("disable-threaded-scrolling");

    // ============================================================
    // USER DATA DIR - forcar o CEF a usar a pasta Cache do TinyCEF
    //   %LOCALAPPDATA%\TinyBox_OS\App Box\TinyCEF\Cache
    // ============================================================
    std::wstring cacheDir = TinyCEFPaths::Cache();
    if (!cacheDir.empty())
    {
        command_line->AppendSwitchWithValue("user-data-dir", CefString(cacheDir));
        LogDebugFormat("[TinyCEF] user-data-dir: %s", TinyCEFPaths::ToUtf8(cacheDir).c_str());
    }

    // Detectar se somos o processo principal do browser
    std::string procType = process_type.ToString();
    bool is_browser_process = procType.empty();

    // ============================================================
    // EXTENSION SETUP - carregada direto da pasta do TinyCEF
    //   %LOCALAPPDATA%\TinyBox_OS\App Box\TinyCEF\extensions\ublock
    // (so no processo browser)
    // ============================================================
    if (is_browser_process)
    {
        std::wstring extension_dir = TinyCEFPaths::Root() + L"\\extensions\\ublock";
        std::string extension_dir_utf8 = TinyCEFPaths::ToUtf8(extension_dir);

        LogDebugFormat("[TinyCEF] Extension dir: %s", extension_dir_utf8.c_str());

        if (TinyCEFPaths::FileExists(extension_dir + L"\\manifest.json"))
        {
            command_line->AppendSwitchWithValue("load-extension", CefString(extension_dir));
            command_line->AppendSwitchWithValue("disable-extensions-except", CefString(extension_dir));

            g_extension_dir = extension_dir_utf8;

            LogDebug("[TinyCEF] Extension loaded successfully");
        }
        else
        {
            LogDebug("[TinyCEF] WARNING: Extension not found in TinyCEF folder");
        }
    } // is_browser_process

    command_line->AppendSwitch("no-sandbox");
    command_line->AppendSwitch("extensions-on-chrome-urls");
    command_line->AppendSwitch("disable-web-security");
    command_line->AppendSwitch("allow-running-insecure-content");
    command_line->AppendSwitch("disable-extensions-http-throttling");
    command_line->AppendSwitch("allow-file-access-from-files");

    // FLAGS PARA EXTENSOES
    command_line->AppendSwitch("allow-chrome-scheme");
    command_line->AppendSwitchWithValue("extensions-install-verification", "bootstrap");
    command_line->AppendSwitch("enable-extensions");
    command_line->AppendSwitch("disable-extensions-file-access-check");
    command_line->AppendSwitch("enable-extension-activity-logging");
    command_line->AppendSwitchWithValue("allow-extension-activity-ui", "true");
    command_line->AppendSwitch("allow-chrome-scheme-url");
    command_line->AppendSwitch("enable-experimental-extension-apis");
    command_line->AppendSwitch("disable-logging");

    // ============================================================
    // PERFORMANCE (OSR)
    // ============================================================
    if (!command_line->HasSwitch("force-device-scale-factor"))
    {
        command_line->AppendSwitchWithValue("force-device-scale-factor", "1.0");
    }

    command_line->AppendSwitch("disable-gpu-compositing");
    command_line->AppendSwitch("enable-gpu-rasterization");
    command_line->AppendSwitch("disable-frame-rate-limit");
    command_line->AppendSwitch("disable-gpu-vsync");
    command_line->AppendSwitch("disable-backgrounding-occluded-windows");
    command_line->AppendSwitch("disable-renderer-backgrounding");
    command_line->AppendSwitch("disable-background-timer-throttling");
    command_line->AppendSwitch("disable-hang-monitor");
    command_line->AppendSwitchWithValue("num-raster-threads", "4");
}

CefRefPtr<CefBrowserProcessHandler> TinyCEFApp::GetBrowserProcessHandler()
{
    return this;
}

void TinyCEFApp::OnContextInitialized()
{
    LogDebug("[TinyCEF] OnContextInitialized - CEF context inicializado");
}

CefRefPtr<CefRenderProcessHandler> TinyCEFApp::GetRenderProcessHandler()
{
    return this;
}

void TinyCEFApp::OnWebKitInitialized()
{}

void TinyCEFApp::OnContextCreated(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context)
{}

void TinyCEFApp::OnContextReleased(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context)
{}

bool TinyCEFApp::OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,
    const CefRefPtr<CefFrame> frame,
    CefProcessId source_process,
    CefRefPtr<CefProcessMessage> message)
{
    return false;
}