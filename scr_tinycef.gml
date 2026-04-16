function tinycef_start_dll()
{
        show_debug_message("[TinyCEF V2.01.6 | CEF 145.0.27]");
        show_debug_message("[TinyCEF DLL] Starting TinyCEF DLL...");

        #macro DLL "TinyCEF.dll"

        // Inicializador (runtime, sem browser_id)
        global.cef_fn_init =
        external_define(DLL, "tinycef_init", dll_cdecl, ty_real, 2, ty_real, ty_real);

        // Locales (sem browser_id)
        global.cef_fn_set_locale =
        external_define(DLL, "tinycef_set_locale", dll_cdecl, ty_real, 1, ty_string);

        // Framerate (browser_id, fps)
        global.cef_fn_set_framerate =
        external_define(DLL, "tinycef_set_framerate", dll_cdecl, ty_real, 2, ty_real, ty_real);

        // Criador de browser (width, height) -> retorna browser_id
        global.cef_fn_create_browser =
        external_define(DLL, "tinycef_create_browser", dll_cdecl, ty_real, 2, ty_real, ty_real);

        global.cef_fn_create_browser_url =
        external_define(DLL, "tinycef_create_browser_url", dll_cdecl, ty_real, 3, ty_real, ty_real, ty_string);

        // Fechador de browser (browser_id)
        global.cef_fn_close_browser =
        external_define(DLL, "tinycef_close_browser", dll_cdecl, ty_real, 1, ty_real);

        // Foco (browser_id, focused)
        global.cef_fn_set_focus =
        external_define(DLL, "tinycef_set_focus", dll_cdecl, ty_real, 2, ty_real, ty_real);

        // Frame buffer (browser_id, buffer_ptr)
        global.cef_fn_set_target_buffer =
        external_define(DLL, "tinycef_set_target_buffer", dll_cdecl, ty_real, 2, ty_real, ty_string);

        global.cef_fn_copy_frame =
        external_define(DLL, "tinycef_copy_frame", dll_cdecl, ty_real, 2, ty_real, ty_real);

        global.cef_fn_frame_ready =
        external_define(DLL, "tinycef_frame_ready", dll_cdecl, ty_real, 1, ty_real);

        // URL e Titulo (browser_id, url / browser_id)
        global.cef_fn_load_url =
        external_define(DLL, "tinycef_load_url", dll_cdecl, ty_real, 2, ty_real, ty_string);

        global.cef_fn_get_url =
        external_define(DLL, "tinycef_get_url", dll_cdecl, ty_string, 1, ty_real);

        global.cef_fn_get_title =
        external_define(DLL, "tinycef_get_title", dll_cdecl, ty_string, 1, ty_real);

        global.cef_fn_url_changed =
        external_define(DLL, "tinycef_url_changed", dll_cdecl, ty_real, 1, ty_real);

        global.cef_fn_title_changed =
        external_define(DLL, "tinycef_title_changed", dll_cdecl, ty_real, 1, ty_real);

        // Navegacao (browser_id)
        global.cef_fn_go_back =
        external_define(DLL, "tinycef_go_back", dll_cdecl, ty_real, 1, ty_real);

        global.cef_fn_go_forward =
        external_define(DLL, "tinycef_go_forward", dll_cdecl, ty_real, 1, ty_real);

        global.cef_fn_can_go_back =
        external_define(DLL, "tinycef_can_go_back", dll_cdecl, ty_real, 1, ty_real);

        global.cef_fn_can_go_forward =
        external_define(DLL, "tinycef_can_go_forward", dll_cdecl, ty_real, 1, ty_real);

        global.cef_fn_reload =
        external_define(DLL, "tinycef_reload", dll_cdecl, ty_real, 1, ty_real);

        global.cef_fn_stop_load =
        external_define(DLL, "tinycef_stop_load", dll_cdecl, ty_real, 1, ty_real);

        // Favicon (browser_id)
        global.cef_fn_favicon_changed =
        external_define(DLL, "tinycef_favicon_changed", dll_cdecl, ty_real, 1, ty_real);

        global.cef_fn_get_favicon_width_px =
        external_define(DLL, "tinycef_get_favicon_width_px", dll_cdecl, ty_real, 1, ty_real);

        global.cef_fn_get_favicon_height_px =
        external_define(DLL, "tinycef_get_favicon_height_px", dll_cdecl, ty_real, 1, ty_real);

        global.cef_fn_get_favicon_rgba_size =
        external_define(DLL, "tinycef_get_favicon_rgba_size", dll_cdecl, ty_real, 1, ty_real);

        global.cef_fn_copy_favicon_rgba =
        external_define(DLL, "tinycef_copy_favicon_rgba", dll_cdecl, ty_real, 3, ty_real, ty_string, ty_real);

        // Mouse (browser_id, x, y, [button])
        global.cef_fn_mouse_move =
        external_define(DLL, "tinycef_mouse_move", dll_cdecl, ty_real, 3, ty_real, ty_real, ty_real);

        global.cef_fn_mouse_down =
        external_define(DLL, "tinycef_mouse_down", dll_cdecl, ty_real, 4, ty_real, ty_real, ty_real, ty_real);

        global.cef_fn_mouse_up =
        external_define(DLL, "tinycef_mouse_up", dll_cdecl, ty_real, 4, ty_real, ty_real, ty_real, ty_real);

        global.cef_fn_mouse_wheel =
        external_define(DLL, "tinycef_mouse_wheel", dll_cdecl, ty_real, 4, ty_real, ty_real, ty_real, ty_real);

        // Teclado (browser_id, key/code)
        global.cef_fn_key_down =
        external_define(DLL, "tinycef_key_down", dll_cdecl, ty_real, 2, ty_real, ty_real);

        global.cef_fn_key_up =
        external_define(DLL, "tinycef_key_up", dll_cdecl, ty_real, 2, ty_real, ty_real);

        global.cef_fn_key_char =
        external_define(DLL, "tinycef_char", dll_cdecl, ty_real, 2, ty_real, ty_real);

        // Shutdown (sem browser_id)
        global.cef_fn_shutdown =
        external_define(DLL, "tinycef_shutdown", dll_cdecl, ty_real, 0);

        // Utilitarios (sem browser_id)
        global.cef_fn_get_ublock_url =
        external_define(DLL, "tinycef_get_ublock_url", dll_cdecl, ty_string, 0);

        global.cef_fn_set_ublock_id =
        external_define(DLL, "tinycef_set_ublock_id", dll_cdecl, ty_real, 1, ty_string);

        global.cef_fn_refresh_ublock_id =
        external_define(DLL, "tinycef_refresh_ublock_id", dll_cdecl, ty_real, 0);

        global.cef_fn_get_ublock_id =
        external_define(DLL, "tinycef_get_ublock_id", dll_cdecl, ty_string, 0);

        global.cef_fn_get_ublock_source =
        external_define(DLL, "tinycef_get_ublock_source", dll_cdecl, ty_string, 0);

        show_debug_message("[TinyCEF-DLL] TinyCEF DLL Started! (multi-browser v2.0)");
}

// ============================================================
// Runtime (sem browser_id)
// ============================================================
function tinycef_set_locale(locale)
{
        show_debug_message("[TinyCEF RT] Predefining CEF Locale...");

        if (!variable_global_exists("cef_fn_set_locale"))
        {
                show_debug_message("[TinyCEF RT] FATAL ERROR! TinyCEF DLL not initialized.");
                return false;
        }

        show_debug_message("[TinyCEF RT] Locale \"" + locale + "\" was set.");
        return external_call(global.cef_fn_set_locale, locale);
}

function tinycef_init(width, height)
{
        show_debug_message("[TinyCEF RT] TinyCEF Runtime Initialization called.");

        if !file_exists("TinyCEF//CEF")
        {
                show_debug_message("[TinyCEF RT] Runtime is OFF. Starting...");
                var result = external_call(global.cef_fn_init, width, height);

                if (result)
                {
                        show_debug_message("[TinyCEF RT] Runtime successfully started!");
                        return true;
                }
                else
                {
                        show_debug_message("[TinyCEF RT] Runtime returned an error.");
                        return false;
                }
        }
        else
        {
                show_debug_message("[TinyCEF RT] RT is already ON.");
        }
}

function tinycef_shutdown()
{
        show_debug_message("[TinyCEF RT] Shutting TinyCEF Runtime down...");
        return external_call(global.cef_fn_shutdown);
}

// ============================================================
// Browser (browser_id = slot retornado por tinycef_create_browser)
// ============================================================
function tinycef_create_browser(width, height)
{
        show_debug_message("[TinyCEF Browser Handler] Creating browser instance...");
        var slot = external_call(global.cef_fn_create_browser, width, height);
        show_debug_message("[TinyCEF Browser Handler] Browser slot: " + string(slot));
        return slot; // retorna o browser_id (slot index)
}

/// @param width Largura do browser
/// @param height Altura do browser
/// @param start_url URL inicial (ex: "chrome-extension://ID/options.html")
/// @returns browser_id (slot index)
/// NOTA: Para abrir paginas de extensao (chrome-extension://), use ESTA funcao.
/// O CEF requer que o browser seja CRIADO com a URL da extensao como URL inicial.
/// Navegar um browser existente para chrome-extension:// da ERR_BLOCKED_BY_CLIENT.
function tinycef_create_browser_url(width, height, start_url)
{
        show_debug_message("[TinyCEF Browser Handler] Creating browser with URL: " + start_url);
        var slot = external_call(global.cef_fn_create_browser_url, width, height, start_url);
        show_debug_message("[TinyCEF Browser Handler] Browser slot (URL): " + string(slot));
        return slot;
}

function tinycef_close_browser(browser_id)
{
        show_debug_message("[TinyCEF Browser Handler] Closing browser slot: " + string(browser_id));
        return external_call(global.cef_fn_close_browser, browser_id);
}

function tinycef_set_framerate(browser_id, fr)
{
        return external_call(global.cef_fn_set_framerate, browser_id, fr);
}

function tinycef_set_focus(browser_id, focused)
{
        return external_call(global.cef_fn_set_focus, browser_id, focused);
}

// ============================================================
// Frame (per-browser)
// ============================================================
function tinycef_frame_ready(browser_id)
{
        return external_call(global.cef_fn_frame_ready, browser_id);
}

function tinycef_set_target_buffer(browser_id, buffer_ptr)
{
        return external_call(global.cef_fn_set_target_buffer, browser_id, buffer_ptr);
}

function tinycef_copy_frame(browser_id, size)
{
        return external_call(global.cef_fn_copy_frame, browser_id, size);
}

// ============================================================
// URL / Titulo / Navegacao (per-browser)
// ============================================================
function tinycef_load_url(browser_id, url)
{
        show_debug_message("[TinyCEF] load_url slot=" + string(browser_id) + " " + url);
        return external_call(global.cef_fn_load_url, browser_id, url);
}

function tinycef_get_url(browser_id)
{
        return external_call(global.cef_fn_get_url, browser_id);
}

function tinycef_get_title(browser_id)
{
        var t = external_call(global.cef_fn_get_title, browser_id);
        var final_t = "";

        if (t == "about:blank")
        {
                final_t = krnl_text(9, 0);
        }
        else
        {
                final_t = t;
        }

        return final_t;
}

function tinycef_url_changed(browser_id)
{
        return external_call(global.cef_fn_url_changed, browser_id);
}

function tinycef_title_changed(browser_id)
{
        return external_call(global.cef_fn_title_changed, browser_id);
}

function tinycef_go_back(browser_id)
{
        return external_call(global.cef_fn_go_back, browser_id);
}

function tinycef_go_forward(browser_id)
{
        return external_call(global.cef_fn_go_forward, browser_id);
}

function tinycef_can_go_back(browser_id)
{
        return external_call(global.cef_fn_can_go_back, browser_id);
}

function tinycef_can_go_forward(browser_id)
{
        return external_call(global.cef_fn_can_go_forward, browser_id);
}

function tinycef_reload(browser_id)
{
        return external_call(global.cef_fn_reload, browser_id);
}

function tinycef_stop_load(browser_id)
{
        return external_call(global.cef_fn_stop_load, browser_id);
}

// ============================================================
// Favicon (per-browser)
// ============================================================
function tinycef_favicon_changed(browser_id)
{
        return external_call(global.cef_fn_favicon_changed, browser_id);
}

function tinycef_get_favicon_width_px(browser_id)
{
        return external_call(global.cef_fn_get_favicon_width_px, browser_id);
}

function tinycef_get_favicon_height_px(browser_id)
{
        return external_call(global.cef_fn_get_favicon_height_px, browser_id);
}

function tinycef_get_favicon_rgba_size(browser_id)
{
        return external_call(global.cef_fn_get_favicon_rgba_size, browser_id);
}

function tinycef_copy_favicon_rgba(browser_id, buffer_ptr, max_size)
{
        return external_call(global.cef_fn_copy_favicon_rgba, browser_id, buffer_ptr, max_size);
}

function tinycef_store_favicon(browser_id, tab_index)
{
        var w = floor(tinycef_get_favicon_width_px(browser_id));
        var h = floor(tinycef_get_favicon_height_px(browser_id));
        var size_rgba = floor(tinycef_get_favicon_rgba_size(browser_id));

        if (w <= 0 || h <= 0 || size_rgba <= 0)
        {
                if (surface_exists(global.browser_favicon_surface[tab_index]))
                {
                        surface_free(global.browser_favicon_surface[tab_index]);
                }

                global.browser_favicon_surface[tab_index] = -1;
                global.browser_favicon_valid[tab_index] = false;
                return;
        }

        var expected = w * h * 4;
        if (size_rgba != expected) return;

        var buff = buffer_create(size_rgba, buffer_fixed, 1);
        var _ptr = buffer_get_address(buff);
        var copied = tinycef_copy_favicon_rgba(browser_id, _ptr, size_rgba);

        if (copied != size_rgba)
        {
                buffer_delete(buff);
                if (surface_exists(global.browser_favicon_surface[tab_index]))
                {
                        surface_free(global.browser_favicon_surface[tab_index]);
                }

                global.browser_favicon_surface[tab_index] = -1;
                global.browser_favicon_valid[tab_index] = false;
                return;
        }

        var surf_src = surface_create(w, h);
        if (!surface_exists(surf_src))
        {
                buffer_delete(buff);
                if (surface_exists(global.browser_favicon_surface[tab_index]))
                {
                        surface_free(global.browser_favicon_surface[tab_index]);
                }

                global.browser_favicon_surface[tab_index] = -1;
                global.browser_favicon_valid[tab_index] = false;
                return;
        }

        buffer_set_surface(buff, surf_src, 0);
        buffer_delete(buff);

        var surf_final = surface_create(16, 16);
        if (!surface_exists(surf_final))
        {
                surface_free(surf_src);
                if (surface_exists(global.browser_favicon_surface[tab_index]))
                {
                        surface_free(global.browser_favicon_surface[tab_index]);
                }

                global.browser_favicon_surface[tab_index] = -1;
                global.browser_favicon_valid[tab_index] = false;
                return;
        }

        surface_set_target(surf_final);
        draw_clear_alpha(c_black, 0);
        draw_surface_stretched(surf_src, 0, 0, 16, 16);
        surface_reset_target();
        surface_free(surf_src);

        if (surface_exists(global.browser_favicon_surface[tab_index]))
        {
                surface_free(global.browser_favicon_surface[tab_index]);
        }

        global.browser_favicon_surface[tab_index] = surf_final;
        global.browser_favicon_valid[tab_index] = true;
}

// ============================================================
// Peripheral Input (per-browser)
// ============================================================
function tinycef_mouse_move(browser_id, x, y)
{
        return external_call(global.cef_fn_mouse_move, browser_id, x, y);
}

function tinycef_mouse_down(browser_id, x, y, button)
{
        return external_call(global.cef_fn_mouse_down, browser_id, x, y, button);
}

function tinycef_mouse_up(browser_id, x, y, button)
{
        return external_call(global.cef_fn_mouse_up, browser_id, x, y, button);
}

function tinycef_mouse_wheel(browser_id, x, y, delta)
{
        return external_call(global.cef_fn_mouse_wheel, browser_id, x, y, delta);
}

function tinycef_key_down(browser_id, key)
{
        return external_call(global.cef_fn_key_down, browser_id, key);
}

function tinycef_key_up(browser_id, key)
{
        return external_call(global.cef_fn_key_up, browser_id, key);
}

function tinycef_char(browser_id, code)
{
        return external_call(global.cef_fn_key_char, browser_id, code);
}

// ============================================================
// Tab Handle (GML-side tab management)
// ============================================================
function tinycef_tabs_init()
{
        global.browser_tabs          = [];
        global.browser_active_index  = -1;
        global.browser_max_tabs      = 5;
        global.browser_next_tab_id   = 0;

        global.browser_favicon_surface = array_create(5, -1);
        global.browser_favicon_valid   = array_create(5, false);
}

function tinycef_tabs_new(url, width, height, _layer, handle)
{
        if (array_length(global.browser_tabs) >= global.browser_max_tabs)
        {
                show_debug_message("[TinyCEF Tab Handler] ERRO: Limite atingido!");
                return -1;
        }

        var tab_id = global.browser_next_tab_id++;

        show_debug_message("[TinyCEF Tab Handler] Criando aba id=" + string(tab_id) + ": " + url);

        var browser_inst = instance_create_layer(BsmLeft, TCEFSpY, _layer, obj_tinycef_core, {l: handle});
        with (browser_inst)
        {
                cef_url        = url;
                visible        = false;
                my_tab_index   = tab_id;
        }

        var idx = array_length(global.browser_tabs);
        array_push(global.browser_tabs,
        {
                id:       tab_id,
                instance: browser_inst,
                url:      url,
                title:    "Nova Guia",
                loading:  true,
        });

        // Garantir que os arrays de favicon cresçam junto
        array_push(global.browser_favicon_surface, -1);
        array_push(global.browser_favicon_valid, false);

        if (global.browser_active_index == -1)
        {
                tinycef_tabs_switch(idx);
        }

        show_debug_message("[TinyCEF Tab Handler] Aba criada indice=" + string(idx) + " id=" + string(tab_id));
        return tab_id;
}

function tinycef_tabs_new_url(url, width, height, _layer, handle)
{
    if (array_length(global.browser_tabs) >= global.browser_max_tabs)
    {
        show_debug_message("[TinyCEF Tab Handler] ERRO: Limite atingido!");
        return -1;
    }

    var tab_id = global.browser_next_tab_id++;

    show_debug_message("[TinyCEF Tab Handler] Criando aba (URL-mode) id=" + string(tab_id) + ": " + url);

    // Passar URL via struct - GameMaker injeta essas variaveis ANTES do Create Event
    var browser_inst = instance_create_layer(BsmLeft, TCEFSpY, _layer, obj_tinycef_core,
    {
        l: handle,
        _cef_start_url: url
    });

    with (browser_inst)
    {
        visible      = false;
        my_tab_index = tab_id;
    }

    var idx = array_length(global.browser_tabs);
    array_push(global.browser_tabs,
    {
        id:       tab_id,
        instance: browser_inst,
        url:      url,
        title:    "Nova Guia",
        loading:  true,
    });

    // Garantir que os arrays de favicon cresçam junto
    array_push(global.browser_favicon_surface, -1);
    array_push(global.browser_favicon_valid, false);

    if (global.browser_active_index == -1)
    {
        tinycef_tabs_switch(idx);
    }

    show_debug_message("[TinyCEF Tab Handler] Aba (URL-mode) criada indice=" + string(idx) + " id=" + string(tab_id));
    return tab_id;
}

function tinycef_tabs_switch(index)
{
        if (index < 0 || index >= array_length(global.browser_tabs))
        {
                show_debug_message("[TinyCEF Tab Handler] ERRO: Indice invalido " + string(index));
                return false;
        }

        for (var i = 0; i < array_length(global.browser_tabs); i++)
        {
                var tab = global.browser_tabs[i];
                if (instance_exists(tab.instance))
                {
                        tab.instance.visible       = false;
                        tab.instance.cef_has_focus = false;
                }
        }

        var active_tab = global.browser_tabs[index];
        if (instance_exists(active_tab.instance))
        {
                active_tab.instance.visible       = true;
                active_tab.instance.cef_has_focus = true;
                global.browser_active_index       = index;
                show_debug_message("[TinyBox Tabs] Aba ativada id=" + string(active_tab.id));
                return true;
        }

        return false;
}

function tinycef_tabs_switch_by_id(tab_id)
{
        for (var i = 0; i < array_length(global.browser_tabs); i++)
        {
                if (global.browser_tabs[i].id == tab_id)
                {
                        return tinycef_tabs_switch(i);
                }
        }
        return false;
}

function tinycef_tabs_close(tab_id)
{
        var index = -1;
        for (var i = 0; i < array_length(global.browser_tabs); i++)
        {
                if (global.browser_tabs[i].id == tab_id) { index = i; break; }
        }
        if (index < 0) { return false; }

        var tab_count = array_length(global.browser_tabs);

        if (tab_count == 1)
        {
                var tab = global.browser_tabs[0];
                if (instance_exists(tab.instance))
                {
                        with (tab.instance) { tinycef_load_url(cef_browser_id, "about:blank"); cef_url = "about:blank"; }
                }
                tab.url   = "about:blank";
                tab.title = "Nova Guia";
                if (surface_exists(global.browser_favicon_surface[0])) { surface_free(global.browser_favicon_surface[0]); }
                global.browser_favicon_surface[0] = -1;
                global.browser_favicon_valid[0]   = false;
                return true;
        }

        var tab = global.browser_tabs[index];
        if (instance_exists(tab.instance))
        {
                with (tab.instance) { tinycef_close_browser(cef_browser_id); instance_destroy(); }
        }
        if (surface_exists(global.browser_favicon_surface[index])) { surface_free(global.browser_favicon_surface[index]); }

        array_delete(global.browser_tabs,           index, 1);
        array_delete(global.browser_favicon_surface, index, 1);
        array_delete(global.browser_favicon_valid,   index, 1);

        if (global.browser_active_index >= array_length(global.browser_tabs))
        {
                global.browser_active_index = array_length(global.browser_tabs) - 1;
        }

        tinycef_tabs_switch(global.browser_active_index);

        // Reposicionar os botoes de tab restantes
        tinycef_tabs_reposition_buttons();

        return true;
}

// ============================================================
// Reposicionar botoes de tab (usado ao fechar uma tab)
// ============================================================
function tinycef_tabs_reposition_buttons()
{
        var ui    = obj_tinycef_ui;
        var tab_w = floor(162 * ui.image_xscale);
        var base_x = ui.x + 4;
        var base_y = ui.y + 32;

        with (obj_tinycef_tab)
        {
                // Encontrar o indice desta tab no array
                var pos = -1;
                for (var i = 0; i < array_length(global.browser_tabs); i++)
                {
                        if (global.browser_tabs[i].id == tab_number) { pos = i; break; }
                }
                // Se nao encontrou (tab destruida), destroi o botao
                if (pos < 0) { instance_destroy(); continue; }

                // Mover para a posicao correta
                x = base_x + (pos * tab_w);
                y = base_y;
        }
}

function tinycef_tabs_get_active()
{
        if (global.browser_active_index >= 0
        && global.browser_active_index < array_length(global.browser_tabs))
        {
                return global.browser_active_index;
        }
        else
        {
                return undefined;
        }
}

function tinycef_tabs_count()
{
        return array_length(global.browser_tabs);
}

function tinycef_tabs_update_info(browser_instance)
{
        var idx = -1;
        var inst_tab_id = browser_instance.my_tab_index;

        for (var i = 0; i < array_length(global.browser_tabs); i++)
        {
                if (global.browser_tabs[i].id == inst_tab_id) { idx = i; break; }
        }
        if (idx < 0) { return; }

        var bid = browser_instance.cef_browser_id;
        var tab = global.browser_tabs[idx];

        if (tinycef_url_changed(bid))   { tab.url   = tinycef_get_url(bid); }
        if (tinycef_title_changed(bid)) { tab.title = tinycef_get_title(bid); }
        if (tinycef_favicon_changed(bid))
        {
                tinycef_store_favicon(bid, idx);
        }
}

function tinycef_tabs_cleanup()
{
        show_debug_message("[TinyCEF Tabs] Cleanup start...");

        for (var i = 0; i < array_length(global.browser_tabs); i++)
        {
                var tab = global.browser_tabs[i];

                if (instance_exists(tab.instance))
                {
                        with (tab.instance)
                        {
                                tinycef_close_browser(cef_browser_id);
                                instance_destroy();
                        }
                }
        }

        for (var i = 0; i < array_length(global.browser_favicon_surface); i++)
        {
                if (surface_exists(global.browser_favicon_surface[i]))
                {
                        surface_free(global.browser_favicon_surface[i]);
                }
        }

        global.browser_tabs = [];
        global.browser_active_index = -1;

        global.browser_favicon_surface = array_create(5, -1);
        global.browser_favicon_valid = array_create(5, false);

        show_debug_message("[TinyCEF Tabs] Cleanup done.");
}

function tinycef_process_mouse_button(browser_id, button, rel_x, rel_y)
{
        var now  = mouse_check_button(button);
        var prev = cef_mouse_prev[button];

        if (now && !prev) { tinycef_mouse_down(browser_id, rel_x, rel_y, button); }
        else if (!now && prev) { tinycef_mouse_up(browser_id, rel_x, rel_y, button); }

        cef_mouse_prev[button] = now;
}

// ============================================================
// Utilitarios
// ============================================================
function tinycef_get_ublock_url()
{
        return external_call(global.cef_fn_get_ublock_url);
}

function tinycef_set_ublock_id(ID)
{
        return external_call(global.cef_fn_set_ublock_id, ID);
}

function tinycef_refresh_ublock_id()
{
        return external_call(global.cef_fn_refresh_ublock_id);
}

function tinycef_get_ublock_id()
{
        return external_call(global.cef_fn_get_ublock_id);
}

function tinycef_get_ublock_source()
{
        return external_call(global.cef_fn_get_ublock_source);
}
