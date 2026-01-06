// tinycef_app.cpp - V1.15.0 STABLE [CEF 143.0.13]
#include "tinycef_app.h"
#include "include/cef_command_line.h"
#include "include/cef_v8.h"
#include "include/wrapper/cef_helpers.h"

void TinyCEFApp::OnBeforeCommandLineProcessing(
    const CefString& process_type,
    CefRefPtr<CefCommandLine> command_line)
{
    // ============================================================
    // ⭐ CORE FEATURE: CARET & INPUT (OSR MODE)
    // ============================================================

    // Habilita o cursor de texto (caret) para campos de input no modo OSR
    command_line->AppendSwitch("enable-caret-browsing");

    // Permite foco espacial (essencial para navegação via teclado/GML)
    command_line->AppendSwitchWithValue("enable-blink-features", "FocuslessSpatialNavigation");

    // Impede que o scroll interfira no desenho do caret
    command_line->AppendSwitch("disable-threaded-scrolling");

    // ============================================================
    // ⭐ PERFORMANCE E COMPATIBILIDADE
    // ============================================================

    // Trava a escala em 1.0 para manter precisão de cliques no GameMaker
    if (!command_line->HasSwitch("force-device-scale-factor")) {
        command_line->AppendSwitchWithValue("force-device-scale-factor", "1.0");
    }

    // Otimizações para Renderização Off-Screen (OSR)
    command_line->AppendSwitch("disable-gpu-compositing");
    command_line->AppendSwitch("enable-begin-frame-scheduling");

    // Melhora a performance de renderização de fontes e elementos 2D
    command_line->AppendSwitch("enable-gpu-rasterization");
}

CefRefPtr<CefBrowserProcessHandler> TinyCEFApp::GetBrowserProcessHandler()
{
    return this;
}

void TinyCEFApp::OnContextInitialized()
{
}

CefRefPtr<CefRenderProcessHandler> TinyCEFApp::GetRenderProcessHandler()
{
    return this;
}

void TinyCEFApp::OnWebKitInitialized()
{
}

void TinyCEFApp::OnContextCreated(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    CefRefPtr<CefV8Context> context)
{
}

void TinyCEFApp::OnContextReleased(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    CefRefPtr<CefV8Context> context)
{
}

bool TinyCEFApp::OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,
    const CefRefPtr<CefFrame> frame,
    CefProcessId source_process,
    CefRefPtr<CefProcessMessage> message)
{
    return false;
}