// tinycef-sp.cpp - VERSÃO INTEGRAL PARA CEF 143
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include "..\TinyCEF 2025\tinycef_app.h"
#include "include/cef_app.h"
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

int WINAPI wWinMain(
    _In_     HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_     LPWSTR    lpCmdLine,
    _In_     int       nCmdShow
)
{
    CefMainArgs main_args(hInstance);

    // ⭐ Criar a estrutura do App que contém o OnRegisterCustomSchemes
    CefRefPtr<TinyCEFApp> app = new TinyCEFApp();

    // Executar o subprocesso repassando o app para registrar os esquemas no Renderizador
    SetPriorityClass(GetCurrentProcess(), ABOVE_NORMAL_PRIORITY_CLASS);
    int result = CefExecuteProcess(main_args, app, nullptr);

    if (result >= 0) {
        return result;
    }

    return -1;
}