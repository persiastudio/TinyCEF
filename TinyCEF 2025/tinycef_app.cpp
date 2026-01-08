//tinycef-app.cpp
#include "tinycef_app.h"
#include "include/cef_command_line.h"
#include "include/cef_v8.h"
#include "include/wrapper/cef_helpers.h"
#include <string>

// ⭐ Define permissões para o protocolo chrome-extension://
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
    // ⭐ CORE: CARET & INPUT
    // ============================================================
    command_line->AppendSwitch("enable-caret-browsing");
    command_line->AppendSwitchWithValue("enable-blink-features", "FocuslessSpatialNavigation");
    command_line->AppendSwitch("disable-threaded-scrolling");

    // ============================================================
    // ⭐ EXTENSION SETUP (uBlock Origin Lite)
    // ============================================================

    std::string extension_path = "extensions/ublock";
    command_line->AppendSwitchWithValue("load-extension", extension_path);

    command_line->AppendSwitch("no-sandbox");
    command_line->AppendSwitch("extensions-on-chrome-urls");
    command_line->AppendSwitch("disable-web-security");
    command_line->AppendSwitch("allow-running-insecure-content");

    // Garante que apenas esta extensão seja carregada e não bloqueada
    command_line->AppendSwitchWithValue("disable-extensions-except", extension_path);
    command_line->AppendSwitch("disable-extensions-http-throttling");

    // --- NOVAS FLAGS ADICIONADAS ---
    command_line->AppendSwitch("allow-chrome-scheme");
    command_line->AppendSwitchWithValue("extensions-install-verification", "bootstrap");
    command_line->AppendSwitch("enable-extensions");
    // -------------------------------

    // ============================================================
    // ⭐ PERFORMANCE (OSR)
    // ============================================================
    if (!command_line->HasSwitch("force-device-scale-factor")) {
        command_line->AppendSwitchWithValue("force-device-scale-factor", "1.0");
    }

    command_line->AppendSwitch("disable-gpu-compositing");
    command_line->AppendSwitch("enable-begin-frame-scheduling");
    command_line->AppendSwitch("enable-gpu-rasterization");
}

CefRefPtr<CefBrowserProcessHandler> TinyCEFApp::GetBrowserProcessHandler() { return this; }
void TinyCEFApp::OnContextInitialized() {}
CefRefPtr<CefRenderProcessHandler> TinyCEFApp::GetRenderProcessHandler() { return this; }
void TinyCEFApp::OnWebKitInitialized() {}
void TinyCEFApp::OnContextCreated(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context) {}
void TinyCEFApp::OnContextReleased(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context) {}
bool TinyCEFApp::OnProcessMessageReceived(CefRefPtr<CefBrowser> browser, const CefRefPtr<CefFrame> frame, CefProcessId source_process, CefRefPtr<CefProcessMessage> message) { return false; }