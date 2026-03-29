//tinycef-app.cpp
#include "tinycef_app.h"
#include "include/cef_command_line.h"
#include "include/cef_v8.h"
#include "include/wrapper/cef_helpers.h"
#include <string>
#include <Windows.h>
#include <shlobj.h>
#include <shlwapi.h>

#pragma comment(lib, "shlwapi.lib")

// ⭐ Função auxiliar para obter o diretório da DLL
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

// ⭐ Obtém LocalAppData
static std::string GetLocalAppDataPath()
{
    char path[MAX_PATH];
    HRESULT hr = SHGetFolderPathA(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, path);

    if (FAILED(hr))
    {
        return "";
    }

    return std::string(path);
}

// ⭐ Copia diretório recursivamente
static bool CopyDirectoryRecursive(const std::string& source, const std::string& dest)
{
    // Cria o diretório de destino
    CreateDirectoryA(dest.c_str(), nullptr);

    std::string searchPath = source + "\\*";
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

    if (hFind == INVALID_HANDLE_VALUE)
    {
        return false;
    }

    do
    {
        std::string fileName = findData.cFileName;

        // Ignora . e ..
        if (fileName == "." || fileName == "..")
            continue;

        std::string sourcePath = source + "\\" + fileName;
        std::string destPath = dest + "\\" + fileName;

        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            // Diretório: copiar recursivamente
            CopyDirectoryRecursive(sourcePath, destPath);
        }
        else
        {
            // Arquivo: copiar
            CopyFileA(sourcePath.c_str(), destPath.c_str(), FALSE);
        }
    } while (FindNextFileA(hFind, &findData));

    FindClose(hFind);
    return true;
}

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
    // ⭐ EXTENSION SETUP - COPIA PARA LOCALAPPDATA
    // ============================================================

    std::string dll_dir = GetTinyCEFDirectory();
    std::string extension_source = dll_dir + "\\extensions\\ublock";

    // Local seguro sem espaços: LocalAppData
    std::string appdata = GetLocalAppDataPath();
    std::string extension_dest = appdata + "\\TinyBox_OS\\TinyCEF\\extensions\\ublock";

    OutputDebugStringA("[TinyCEF] Source extension: ");
    OutputDebugStringA(extension_source.c_str());
    OutputDebugStringA("\n[TinyCEF] Dest extension: ");
    OutputDebugStringA(extension_dest.c_str());
    OutputDebugStringA("\n");

    // Verifica se a extensão original existe
    DWORD attrs = GetFileAttributesA(extension_source.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY))
    {
        // Verifica se já foi copiada
        std::string manifest_dest = extension_dest + "\\manifest.json";
        DWORD manifest_attrs = GetFileAttributesA(manifest_dest.c_str());

        if (manifest_attrs == INVALID_FILE_ATTRIBUTES)
        {
            // Ainda não foi copiada - copiar agora
            OutputDebugStringA("[TinyCEF] Copying extension to LocalAppData...\n");

            std::string dest_parent = appdata + "\\TinyBox_OS\\TinyCEF\\extensions";
            CreateDirectoryA((appdata + "\\TinyBox_OS").c_str(), nullptr);
            CreateDirectoryA((appdata + "\\TinyBox_OS\\TinyCEF").c_str(), nullptr);
            CreateDirectoryA(dest_parent.c_str(), nullptr);

            if (CopyDirectoryRecursive(extension_source, extension_dest))
            {
                OutputDebugStringA("[TinyCEF] Extension copied successfully\n");
            }
            else
            {
                OutputDebugStringA("[TinyCEF] WARNING: Failed to copy extension\n");
            }
        }
        else
        {
            OutputDebugStringA("[TinyCEF] Extension already exists in LocalAppData\n");
        }

        // Usar a versão copiada
        manifest_attrs = GetFileAttributesA(manifest_dest.c_str());
        if (manifest_attrs != INVALID_FILE_ATTRIBUTES)
        {
            OutputDebugStringA("[TinyCEF] Loading extension from: ");
            OutputDebugStringA(extension_dest.c_str());
            OutputDebugStringA("\n");

            command_line->AppendSwitchWithValue("load-extension", extension_dest);
            command_line->AppendSwitchWithValue("disable-extensions-except", extension_dest);

            OutputDebugStringA("[TinyCEF] Extension loaded successfully\n");
        }
        else
        {
            OutputDebugStringA("[TinyCEF] WARNING: Extension not found after copy\n");
        }
    }
    else
    {
        OutputDebugStringA("[TinyCEF] WARNING: Source extension directory not found\n");
    }

    command_line->AppendSwitch("no-sandbox");
    command_line->AppendSwitch("extensions-on-chrome-urls");
    command_line->AppendSwitch("disable-web-security");
    command_line->AppendSwitch("allow-running-insecure-content");
    command_line->AppendSwitch("disable-extensions-http-throttling");

    // --- FLAGS PARA EXTENSÕES ---
    command_line->AppendSwitch("allow-chrome-scheme");
    command_line->AppendSwitchWithValue("extensions-install-verification", "bootstrap");
    command_line->AppendSwitch("enable-extensions");
    command_line->AppendSwitch("disable-extensions-file-access-check");
    command_line->AppendSwitch("enable-extension-activity-logging");
    command_line->AppendSwitchWithValue("allow-extension-activity-ui", "true");
    command_line->AppendSwitch("allow-chrome-scheme-url");
    command_line->AppendSwitch("enable-experimental-extension-apis");

    // ⭐ Desabilitar logging para não abrir CMD
    command_line->AppendSwitch("disable-logging");

    // ============================================================
    // ⭐ PERFORMANCE (OSR)
    // ============================================================
    if (!command_line->HasSwitch("force-device-scale-factor"))
    {
        command_line->AppendSwitchWithValue("force-device-scale-factor", "1.0");
    }

    command_line->AppendSwitch("disable-gpu-compositing");
    command_line->AppendSwitch("enable-gpu-rasterization");
    // Sync e framerate estável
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
}

CefRefPtr<CefRenderProcessHandler> TinyCEFApp::GetRenderProcessHandler()
{
    return this;
}

void TinyCEFApp::OnWebKitInitialized()
{
}

void TinyCEFApp::OnContextCreated(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context)
{
}

void TinyCEFApp::OnContextReleased(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context)
{
}

bool TinyCEFApp::OnProcessMessageReceived(CefRefPtr<CefBrowser> browser, const CefRefPtr<CefFrame> frame, CefProcessId source_process, CefRefPtr<CefProcessMessage> message)
{
    return false;
}