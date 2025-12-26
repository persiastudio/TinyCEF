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
    // Inicialização e Locale
    TINYCEF_API double tinycef_set_locale(const char* locale);
    TINYCEF_API double tinycef_init(double width, double height);
    TINYCEF_API double tinycef_shutdown();

    // Gerenciamento de Browser
    TINYCEF_API double tinycef_create_browser(double width, double height);
    TINYCEF_API double tinycef_close_browser();

    // Processamento
    TINYCEF_API double tinycef_set_target_buffer(const char* dst_ptr);
    TINYCEF_API double tinycef_copy_frame(double maxSize);
    TINYCEF_API double tinycef_frame_ready();
    TINYCEF_API double tinycef_do_message_loop_work(); // OBSOLETO: agora é interno

    // Performance (NOVO)
    TINYCEF_API double tinycef_set_framerate(double fps);

    // URL e Navegação
    TINYCEF_API double tinycef_load_url(const char* url);
    TINYCEF_API const char* tinycef_get_url();
    TINYCEF_API const char* tinycef_get_title();
    TINYCEF_API double tinycef_url_changed();
    TINYCEF_API double tinycef_title_changed();

    // Navegação
    TINYCEF_API double tinycef_go_back();
    TINYCEF_API double tinycef_go_forward();
    TINYCEF_API double tinycef_can_go_back();
    TINYCEF_API double tinycef_can_go_forward();
    TINYCEF_API double tinycef_reload();
    TINYCEF_API double tinycef_stop_load();

    // Favicon
    TINYCEF_API double tinycef_favicon_changed();
    TINYCEF_API double tinycef_get_favicon_size();
    TINYCEF_API double tinycef_get_favicon_width_px();
    TINYCEF_API double tinycef_get_favicon_height_px();
    TINYCEF_API double tinycef_get_favicon_rgba_size();
    TINYCEF_API double tinycef_copy_favicon(const char* dst_ptr, double maxSize);
    TINYCEF_API double tinycef_copy_favicon_rgba(const char* dst_ptr, double maxSize);

    // Mouse
    TINYCEF_API double tinycef_mouse_move(double x, double y);
    TINYCEF_API double tinycef_mouse_down(double x, double y, double button);
    TINYCEF_API double tinycef_mouse_up(double x, double y, double button);
    TINYCEF_API double tinycef_mouse_wheel(double x, double y, double delta);

    // Teclado
    TINYCEF_API double tinycef_key_down(double key);
    TINYCEF_API double tinycef_key_up(double key);
    TINYCEF_API double tinycef_char(double code);
}