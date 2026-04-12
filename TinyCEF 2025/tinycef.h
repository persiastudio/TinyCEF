// tinycef.h - V2.0 MULTI-BROWSER
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>

#ifdef TINYCEF_EXPORTS
#define TINYCEF_API __declspec(dllexport)
#else
#define TINYCEF_API __declspec(dllimport)
#endif

extern "C"
{
    // Runtime (sem browser_id - globais do CEF)
    TINYCEF_API double tinycef_set_locale(const char* locale);
    TINYCEF_API double tinycef_init(double width, double height);
    TINYCEF_API double tinycef_shutdown();

    // Browser (browser_id = slot index retornado por tinycef_create_browser)
    TINYCEF_API double tinycef_create_browser(double width, double height);
    TINYCEF_API double tinycef_create_browser_url(double width, double height, const char* start_url);
    TINYCEF_API double tinycef_close_browser(double browser_id);
    TINYCEF_API double tinycef_set_framerate(double browser_id, double fps);
    TINYCEF_API double tinycef_set_focus(double browser_id, double focused);

    // URL/Navegação
    TINYCEF_API double tinycef_load_url(double browser_id, const char* url);
    TINYCEF_API const char* tinycef_get_url(double browser_id);
    TINYCEF_API const char* tinycef_get_title(double browser_id);
    TINYCEF_API double tinycef_url_changed(double browser_id);
    TINYCEF_API double tinycef_title_changed(double browser_id);
    TINYCEF_API double tinycef_go_back(double browser_id);
    TINYCEF_API double tinycef_go_forward(double browser_id);
    TINYCEF_API double tinycef_can_go_back(double browser_id);
    TINYCEF_API double tinycef_can_go_forward(double browser_id);
    TINYCEF_API double tinycef_reload(double browser_id);
    TINYCEF_API double tinycef_stop_load(double browser_id);

    // Frame
    TINYCEF_API double tinycef_set_target_buffer(double browser_id, void* dst);
    TINYCEF_API double tinycef_copy_frame(double browser_id, double maxSize);
    TINYCEF_API double tinycef_frame_ready(double browser_id);
    TINYCEF_API double tinycef_do_message_loop_work();

    // Favicon
    TINYCEF_API double tinycef_favicon_changed(double browser_id);
    TINYCEF_API double tinycef_get_favicon_width_px(double browser_id);
    TINYCEF_API double tinycef_get_favicon_height_px(double browser_id);
    TINYCEF_API double tinycef_get_favicon_rgba_size(double browser_id);
    TINYCEF_API double tinycef_copy_favicon_rgba(double browser_id, void* dst, double maxSize);

    // Mouse
    TINYCEF_API double tinycef_mouse_move(double browser_id, double x, double y);
    TINYCEF_API double tinycef_mouse_down(double browser_id, double x, double y, double button);
    TINYCEF_API double tinycef_mouse_up(double browser_id, double x, double y, double button);
    TINYCEF_API double tinycef_mouse_wheel(double browser_id, double x, double y, double delta);

    // Teclado
    TINYCEF_API double tinycef_key_down(double browser_id, double key);
    TINYCEF_API double tinycef_key_up(double browser_id, double key);
    TINYCEF_API double tinycef_char(double browser_id, double code);

    // Utilitarios
    TINYCEF_API const char* tinycef_get_ublock_url();
    TINYCEF_API double tinycef_set_ublock_id(const char* id);
    TINYCEF_API double tinycef_refresh_ublock_id();
    TINYCEF_API const char* tinycef_get_ublock_id();
    TINYCEF_API const char* tinycef_get_ublock_source();
}