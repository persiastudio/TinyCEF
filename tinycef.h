#pragma once
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <stdint.h>
#include <stddef.h>

#ifdef _WIN32
#define DLL_EXPORT extern "C" __declspec(dllexport)
#else
#define DLL_EXPORT extern "C"
#endif

// ==============================================================
// TinyCEF API — com assinaturas compatíveis com tinycef.cpp
// ==============================================================

// Inicializa: agora só recebe width e height como double
DLL_EXPORT double tinycef_init(double width, double height);

// Navega para uma URL wide-string
DLL_EXPORT double tinycef_load_url(const wchar_t* url);

// Copia o frame para memória do GameMaker
DLL_EXPORT double tinycef_copy_to_memory(double dst_ptr, double maxSize);

// Retorna 1 se há frame pronto
DLL_EXPORT double tinycef_frame_ready();

// Executa loop interno do CEF
DLL_EXPORT double tinycef_do_message_loop_work();

// Encerra tudo
DLL_EXPORT double tinycef_shutdown();

// ==========================
// MOUSE
// ==========================
DLL_EXPORT double tinycef_mouse_move(double x, double y);
DLL_EXPORT double tinycef_mouse_down(double x, double y, double button);
DLL_EXPORT double tinycef_mouse_up(double x, double y, double button);
DLL_EXPORT double tinycef_mouse_wheel(double x, double y, double delta);

// ==========================
// TECLADO
// ==========================
DLL_EXPORT double tinycef_key_down(double key_code);
DLL_EXPORT double tinycef_key_up(double key_code);
DLL_EXPORT double tinycef_char(double char_code);
