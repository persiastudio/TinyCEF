// tinycef_app.cpp
#include "tinycef_app.h"
#include "include/cef_command_line.h"
#include "include/cef_v8.h"
#include "include/wrapper/cef_helpers.h"
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <Windows.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <stdio.h>

#pragma comment(lib, "shlwapi.lib")

// ═══════════════════════════════════════════════════════════════
// Globals compartilhados
// ═══════════════════════════════════════════════════════════════
std::string g_extension_dir = "";

// ═══════════════════════════════════════════════════════════════
// Helpers de logging (single-line)
// ═══════════════════════════════════════════════════════════════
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

static void LogDebugString(const std::string& msg)
{
    OutputDebugStringA(msg.c_str());
    OutputDebugStringA("\n");
}

// ═══════════════════════════════════════════════════════════════
// Funcoes auxiliares
// ═══════════════════════════════════════════════════════════════
static std::string GetTinyCEFDirectory()
{
    char dllPath[MAX_PATH];
    HMODULE hModule = NULL;

    if (GetModuleHandleExA(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        (LPCSTR)&GetTinyCEFDirectory,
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
            GetModuleFileNameA(NULL, dllPath, MAX_PATH);
        }
    }

    std::string path = dllPath;
    size_t lastSlash = path.find_last_of("\\/");
    if (lastSlash != std::string::npos)
    {
        return path.substr(0, lastSlash);
    }

    return "";
}

static std::string GetLocalAppDataPath()
{
    char path[MAX_PATH];
    HRESULT hr = SHGetFolderPathA(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, path);
    if (FAILED(hr)) return "";
    return std::string(path);
}

static bool CopyDirectoryRecursive(const std::string& source, const std::string& dest)
{
    CreateDirectoryA(dest.c_str(), nullptr);

    std::string searchPath = source + "\\*";
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

    if (hFind == INVALID_HANDLE_VALUE) return false;

    do
    {
        std::string fileName = findData.cFileName;
        if (fileName == "." || fileName == "..") continue;

        std::string sourcePath = source + "\\" + fileName;
        std::string destPath = dest + "\\" + fileName;

        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            CopyDirectoryRecursive(sourcePath, destPath);
        }
        else
        {
            CopyFileA(sourcePath.c_str(), destPath.c_str(), FALSE);
        }
    } while (FindNextFileA(hFind, &findData));

    FindClose(hFind);
    return true;
}

// ═══════════════════════════════════════════════════════════════
// TinyCEFApp
// ═══════════════════════════════════════════════════════════════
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
    // USER DATA DIR - Forcar o CEF a usar nosso diretorio
    // ============================================================
    std::string _appdata = GetLocalAppDataPath();
    if (!_appdata.empty())
    {
        std::string userDataDir = _appdata + "\\TinyBox_OS\\TinyCEF";
        command_line->AppendSwitchWithValue("user-data-dir", userDataDir);
        LogDebugFormat("[TinyCEF] user-data-dir: %s", userDataDir.c_str());
    }

    // Detectar se somos o processo principal do browser
    std::string procType = process_type.ToString();
    bool is_browser_process = procType.empty();

    // ============================================================
    // EXTENSION SETUP - COPIA PARA LOCALAPPDATA (so no processo browser)
    // ============================================================
    if (is_browser_process)
    {
        std::string dll_dir = GetTinyCEFDirectory();
        std::string extension_source = dll_dir + "\\extensions\\ublock";
        std::string appdata = GetLocalAppDataPath();
        std::string extension_dest = appdata + "\\TinyBox_OS\\TinyCEF\\extensions\\ublock";

        LogDebugFormat("[TinyCEF] Source extension: %s", extension_source.c_str());
        LogDebugFormat("[TinyCEF] Dest extension: %s", extension_dest.c_str());

        DWORD attrs = GetFileAttributesA(extension_source.c_str());
        if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY))
        {
            std::string manifest_dest = extension_dest + "\\manifest.json";
            DWORD manifest_attrs = GetFileAttributesA(manifest_dest.c_str());

            if (manifest_attrs == INVALID_FILE_ATTRIBUTES)
            {
                LogDebug("[TinyCEF] Copying extension to LocalAppData...");

                std::string dest_parent = appdata + "\\TinyBox_OS\\TinyCEF\\extensions";
                CreateDirectoryA((appdata + "\\TinyBox_OS").c_str(), nullptr);
                CreateDirectoryA((appdata + "\\TinyBox_OS\\TinyCEF").c_str(), nullptr);
                CreateDirectoryA(dest_parent.c_str(), nullptr);

                if (CopyDirectoryRecursive(extension_source, extension_dest))
                {
                    LogDebug("[TinyCEF] Extension copied successfully");
                }
                else
                {
                    LogDebug("[TinyCEF] WARNING: Failed to copy extension");
                }
            }
            else
            {
                LogDebug("[TinyCEF] Extension already exists in LocalAppData");
            }

            manifest_attrs = GetFileAttributesA(manifest_dest.c_str());
            if (manifest_attrs != INVALID_FILE_ATTRIBUTES)
            {
                command_line->AppendSwitchWithValue("load-extension", extension_dest);
                command_line->AppendSwitchWithValue("disable-extensions-except", extension_dest);

                g_extension_dir = extension_dest;

                LogDebugFormat("[TinyCEF] Loading extension from: %s", extension_dest.c_str());
                LogDebug("[TinyCEF] Extension loaded successfully");
            }
            else
            {
                LogDebug("[TinyCEF] WARNING: Extension not found after copy");
            }
        }
        else
        {
            LogDebug("[TinyCEF] WARNING: Source extension directory not found");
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
{
}

void TinyCEFApp::OnContextCreated(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context)
{
}

void TinyCEFApp::OnContextReleased(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context)
{
}

bool TinyCEFApp::OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,
    const CefRefPtr<CefFrame> frame,
    CefProcessId source_process,
    CefRefPtr<CefProcessMessage> message)
{
    return false;
}
