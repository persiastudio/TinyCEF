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
    // Opcional: Anexar um debugger se necessário
    // while (!IsDebuggerPresent()) Sleep(100);

    CefMainArgs main_args(hInstance);

    // Criar a estrutura do App
    CefRefPtr<TinyCEFApp> app = new TinyCEFApp();

    // No CEF moderno, as flags enviadas pelo processo pai (DLL) já chegam aqui 
    // via linha de comando automática. Mas podemos reforçar comportamentos 
    // específicos do renderizador aqui se necessário.

    // Executar o subprocesso. 
    // O CefExecuteProcess vai detectar se este é um processo de renderização,
    // de GPU, de utilitário, etc., e agir de acordo.
    int result = CefExecuteProcess(main_args, app, nullptr);

    // Se o resultado for >= 0, significa que o CEF terminou a execução do subprocesso.
    if (result >= 0) {
        return result;
    }

    // Se chegar aqui (retornar -1), algo está errado, pois o subprocesso 
    // deveria ser tratado inteiramente pelo CefExecuteProcess.
    return -1;
}