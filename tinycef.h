// tinycef.h
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifdef TINYCEF_EXPORTS
#define TINYCEF_API __declspec(dllexport)
#else
#define TINYCEF_API __declspec(dllimport)
#endif

extern "C"
{
    // Configuração (antes de init)
    TINYCEF_API double tinycef_set_locale(const char* locale);

    // Inicialização e Browser
    TINYCEF_API double tinycef_init(double width, double height);
    TINYCEF_API double tinycef_reinit_with_locale(const char* locale, double width, double height);
    TINYCEF_API double tinycef_create_browser(double width, double height);
    TINYCEF_API double tinycef_close_browser();
    TINYCEF_API double tinycef_load_url(const char* url);
    TINYCEF_API double tinycef_shutdown();

    // Frame buffer
    TINYCEF_API double tinycef_set_target_buffer(void* dst);
    TINYCEF_API double tinycef_copy_frame(double maxSize);
    TINYCEF_API double tinycef_frame_ready();
    TINYCEF_API double tinycef_do_message_loop_work();

    // Mouse
    TINYCEF_API double tinycef_mouse_move(double x, double y);
    TINYCEF_API double tinycef_mouse_down(double x, double y, double button);
    TINYCEF_API double tinycef_mouse_up(double x, double y, double button);
    TINYCEF_API double tinycef_mouse_wheel(double x, double y, double delta);

    // Teclado
    TINYCEF_API double tinycef_key_down(double key);
    TINYCEF_API double tinycef_key_up(double key);
    TINYCEF_API double tinycef_char(double code);

    // URL e Título
    TINYCEF_API const char* tinycef_get_url();
    TINYCEF_API const char* tinycef_get_title();
    TINYCEF_API double tinycef_url_changed();
    TINYCEF_API double tinycef_title_changed();

    // Favicon
    TINYCEF_API double tinycef_favicon_changed();
    TINYCEF_API double tinycef_get_favicon_size();
    TINYCEF_API double tinycef_copy_favicon(void* dst, double maxSize);
}