#include "tinycef_app.h"
#include "include/cef_command_line.h"
#include "include/cef_v8.h"
#include "include/wrapper/cef_helpers.h"

CefRefPtr<CefBrowserProcessHandler> TinyCEFApp::GetBrowserProcessHandler()
{
    return this;
}

void TinyCEFApp::OnContextInitialized()
{
    CefRefPtr<CefCommandLine> cmd = CefCommandLine::GetGlobalCommandLine();
    cmd->AppendSwitchWithValue("force-device-scale-factor", "1.0");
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
    CefRefPtr<CefFrame> frame,
    CefProcessId source_process,
    CefRefPtr<CefProcessMessage> message)
{
    return false;
}
