// tinycef-sp.cpp
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

// Incluir do projeto principal - ajuste o caminho relativo se necessário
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
    DebugLog("[TinyCEF-SP] wWinMain - Iniciando subprocesso...");

    // Argumentos do subprocesso
    CefMainArgs main_args(hInstance);

    // Ler a command line completa (OBRIGATÓRIO em multiprocess)
    CefRefPtr<CefCommandLine> command_line = CefCommandLine::CreateCommandLine();
    command_line->InitFromString(::GetCommandLineW());

    // Identificar tipo de subprocesso
    const std::string process_type = command_line->GetSwitchValue("type");

    DebugLogFormat("[TinyCEF-SP] wWinMain - Process type: %s",
        process_type.empty() ? "(empty - main process)" : process_type.c_str());

    if (process_type.empty())
    {
        DebugLog("[TinyCEF-SP] wWinMain - ERRO: Este executável é apenas para subprocessos!");
        return -1;
    }

    // ------------------------------------------------------------
    // FLAGS ESPECIAIS — NECESSÁRIAS PARA REATIVAR CARET/SELEÇÃO
    // ------------------------------------------------------------
    DebugLog("[TinyCEF-SP] Habilitando flags para caret e seleção de texto...");

    // Reativa caret piscante do Blink
    command_line->AppendSwitchWithValue("enable-blink-features", "EditableCaret");

    // Reativa highlight azul para seleção de texto
    command_line->AppendSwitchWithValue("enable-features", "TextfieldFocusIndicator");

    // Evita bug interno do CEF que ignora caret sem métricas
    command_line->AppendSwitch("force-enable-metrics");

    DebugLog("[TinyCEF-SP] Flags aplicadas com sucesso.");

    // -----------------------------------------
    // Criar TinyCEFApp para subprocessos
    // -----------------------------------------
    DebugLog("[TinyCEF-SP] wWinMain - Criando TinyCEFApp...");
    CefRefPtr<TinyCEFApp> app = new TinyCEFApp();

    // Executar subprocesso do Chromium
    DebugLog("[TinyCEF-SP] wWinMain - Executando CefExecuteProcess...");
    int result = CefExecuteProcess(main_args, app, nullptr);

    DebugLogFormat("[TinyCEF-SP] wWinMain - CefExecuteProcess retornou: %d", result);
    return result;
}
