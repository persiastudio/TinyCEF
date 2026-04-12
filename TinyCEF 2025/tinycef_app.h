// tinycef_app.h - V2.0 MULTI-BROWSER (sem CefExtensionHandler - CEF 145)
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include "include/cef_app.h"
#include "include/cef_browser_process_handler.h"
#include "include/cef_render_process_handler.h"
#include "include/cef_v8.h"
#include "include/cef_process_message.h"

// NOTA: CEF 145 nao possui cef_extension.h / cef_extension_handler.h
// O ID do uBlock e detectado via escaneamento do diretorio Extensions/ no cache

// Funcoes auxiliares para detectar ID de extensao uBlock (declaradas em tinycef_app.cpp)
void DetectUBlockExtensionID(const std::string& cache_root, const std::string& dll_dir);
void ForceRedetectUBlockID(const std::string& cache_root, const std::string& dll_dir);

class TinyCEFApp :
    public CefApp,
    public CefBrowserProcessHandler,
    public CefRenderProcessHandler
{
public:
    TinyCEFApp() = default;

    // CefApp methods
    void OnRegisterCustomSchemes(CefRawPtr<CefSchemeRegistrar> registrar) override;
    void OnBeforeCommandLineProcessing(
        const CefString& process_type,
        CefRefPtr<CefCommandLine> command_line) override;

    // Browser process
    CefRefPtr<CefBrowserProcessHandler> GetBrowserProcessHandler() override;
    void OnContextInitialized() override;

    // Render process
    CefRefPtr<CefRenderProcessHandler> GetRenderProcessHandler() override;
    void OnWebKitInitialized() override;
    void OnContextCreated(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        CefRefPtr<CefV8Context> context) override;
    void OnContextReleased(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        CefRefPtr<CefV8Context> context) override;
    bool OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,
        const CefRefPtr<CefFrame> frame,
        CefProcessId source_process,
        CefRefPtr<CefProcessMessage> message) override;

private:
    IMPLEMENT_REFCOUNTING(TinyCEFApp);
};