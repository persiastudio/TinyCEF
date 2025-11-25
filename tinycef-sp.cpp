#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include "tinycef_app.h"
#include "include/cef_app.h"
#include "include/cef_command_line.h"

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int)
{
    // Argumentos do subprocesso
    CefMainArgs main_args(hInstance);

    // Fundamental: ler a command line completa
    CefRefPtr<CefCommandLine> command_line = CefCommandLine::CreateCommandLine();
    command_line->InitFromString(::GetCommandLineW());

    // Identifica que tipo de subprocesso este EXE está sendo chamado para executar
    const std::string process_type = command_line->GetSwitchValue("type");

    // Se NÃO for subprocesso → retorne imediatamente
    if (process_type.empty())
    {
        // Processo principal nunca deve entrar aqui no SP
        return -1;
    }

    // Agora sim: criar o TinyCEFApp para subprocessos (renderer, gpu, utility…)
    CefRefPtr<TinyCEFApp> app = new TinyCEFApp();

    // Executar subprocesso
    return CefExecuteProcess(main_args, app, nullptr);
}
