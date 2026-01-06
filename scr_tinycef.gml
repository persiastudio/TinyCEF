//DLL e Runtime
function tinycef_start_dll()
{
	show_debug_message("[TinyCEF DLL - V1.15.1 | CEF 143.0.13]");
	show_debug_message("[TinyCEF DLL] Starting TinyCEF DLL...");
	
	#macro DLL "TinyCEF.dll"
	
	// Inicializador
	global.cef_fn_init = 
	external_define(DLL, "tinycef_init", dll_cdecl, ty_real, 2, ty_real, ty_real);
	
	// Locales
	global.cef_fn_set_locale = 
	external_define(DLL, "tinycef_set_locale", dll_cdecl, ty_real, 1, ty_string);
	
	// Framerate
	global.cef_fn_set_framerate = 
	external_define(DLL, "tinycef_set_framerate", dll_cdecl, ty_real, 1, ty_real);
	
	// Criador e fechador de browser 
	global.cef_fn_create_browser = 
	external_define(DLL, "tinycef_create_browser", dll_cdecl, ty_real, 2, ty_real, ty_real);
	
	global.cef_fn_close_browser = 
	external_define(DLL, "tinycef_close_browser", dll_cdecl, ty_real, 0);

	// Foco (Novo para Caret/Cursor)
	global.cef_fn_set_focus = 
	external_define(DLL, "tinycef_set_focus", dll_cdecl, ty_real, 1, ty_real);
	
	// ⭐ CORRIGIDO: Manter ty_string (GameMaker passa ponteiro como string)
	global.cef_fn_set_target_buffer = 
	external_define(DLL, "tinycef_set_target_buffer", dll_cdecl, ty_real, 1, ty_string);
	
	global.cef_fn_copy_frame = 
	external_define(DLL, "tinycef_copy_frame", dll_cdecl, ty_real, 1, ty_real);
	
	global.cef_fn_frame_ready = 
	external_define(DLL, "tinycef_frame_ready", dll_cdecl, ty_real, 0);
	
	// URL e Título
	global.cef_fn_load_url = 
	external_define(DLL, "tinycef_load_url", dll_cdecl, ty_real, 1, ty_string);
	
	global.cef_fn_get_url = 
	external_define(DLL, "tinycef_get_url", dll_cdecl, ty_string, 0);
	
	global.cef_fn_get_title = 
	external_define(DLL, "tinycef_get_title", dll_cdecl, ty_string, 0);
	
	global.cef_fn_url_changed = 
	external_define(DLL, "tinycef_url_changed", dll_cdecl, ty_real, 0);
	
	global.cef_fn_title_changed = 
	external_define(DLL, "tinycef_title_changed", dll_cdecl, ty_real, 0);
	
	// Navegação
	global.cef_fn_go_back = 
	external_define(DLL, "tinycef_go_back", dll_cdecl, ty_real, 0);
	
	global.cef_fn_go_forward = 
	external_define(DLL, "tinycef_go_forward", dll_cdecl, ty_real, 0);
	
	global.cef_fn_can_go_back = 
	external_define(DLL, "tinycef_can_go_back", dll_cdecl, ty_real, 0);
	
	global.cef_fn_can_go_forward = 
	external_define(DLL, "tinycef_can_go_forward", dll_cdecl, ty_real, 0);
	
	global.cef_fn_reload = 
	external_define(DLL, "tinycef_reload", dll_cdecl, ty_real, 0);
	
	global.cef_fn_stop_load = 
	external_define(DLL, "tinycef_stop_load", dll_cdecl, ty_real, 0);
	
	// ⭐ Favicon RGBA (NOVO)
	global.cef_fn_favicon_changed = 
	external_define(DLL, "tinycef_favicon_changed", dll_cdecl, ty_real, 0);
	
	global.cef_fn_get_favicon_width_px = 
	external_define(DLL, "tinycef_get_favicon_width_px", dll_cdecl, ty_real, 0);
	
	global.cef_fn_get_favicon_height_px = 
	external_define(DLL, "tinycef_get_favicon_height_px", dll_cdecl, ty_real, 0);
	
	global.cef_fn_get_favicon_rgba_size = 
	external_define(DLL, "tinycef_get_favicon_rgba_size", dll_cdecl, ty_real, 0);
	
	// ⭐ CORRIGIDO: ty_string
	global.cef_fn_copy_favicon_rgba =
	external_define(DLL, "tinycef_copy_favicon_rgba", dll_cdecl, ty_real, 2, ty_string, ty_real);
	
	// Mouse
	global.cef_fn_mouse_move = 
	external_define(DLL, "tinycef_mouse_move", dll_cdecl, ty_real, 2, ty_real, ty_real);
	
	global.cef_fn_mouse_down = 
	external_define(DLL, "tinycef_mouse_down", dll_cdecl, ty_real, 3, ty_real, ty_real, ty_real);
	
	global.cef_fn_mouse_up = 
	external_define(DLL, "tinycef_mouse_up", dll_cdecl, ty_real, 3, ty_real, ty_real, ty_real);
	
	global.cef_fn_mouse_wheel = 
	external_define(DLL, "tinycef_mouse_wheel", dll_cdecl, ty_real, 3, ty_real, ty_real, ty_real);
	
	// Teclado
	global.cef_fn_key_down = 
	external_define(DLL, "tinycef_key_down", dll_cdecl, ty_real, 1, ty_real);
	
	global.cef_fn_key_up = 
	external_define(DLL, "tinycef_key_up", dll_cdecl, ty_real, 1, ty_real);
	
	global.cef_fn_key_char = 
	external_define(DLL, "tinycef_char", dll_cdecl, ty_real, 1, ty_real);
	
	// Shutdown
	global.cef_fn_shutdown = 
	external_define(DLL, "tinycef_shutdown", dll_cdecl, ty_real, 0);
	
	show_debug_message("[TinyCEF-DLL] TinyCEF DLL Started!");
}

function tinycef_set_locale(locale)
{
	show_debug_message("[TinyCEF RT] Predefining CEF Locale...");
	
	if (!variable_global_exists("cef_fn_set_locale"))
	{
		show_debug_message("[TinyCEF RT] FATAL ERROR! TinyCEF DLL not initialized.");
		show_debug_message("[TinyCEF RT] Aborting Locale definition.");
		return false;
	}
	
	show_debug_message("[TinyCEF RT] Locale \"" + locale + "\" was set.");
	return external_call(global.cef_fn_set_locale, locale);
}

function tinycef_set_framerate(fr)
{
	show_debug_message("[TinyCEF Browser Handler] Setting framerate: " + string(fr));
	return external_call(global.cef_fn_set_framerate, fr);
}

function tinycef_set_focus(focused)
{
	// focused deve ser true (1) ou false (0)
	show_debug_message("[TinyCEF Browser Handler] Setting focus: " + string(focused));
	return external_call(global.cef_fn_set_focus, focused);
}

function tinycef_init(width, height)
{
	show_debug_message("[TinyCEF RT] TinyCEF Runtime Initialization called.");
	show_debug_message("[TinyCEF RT] Checking Runtime status...");
	
	if !file_exists("cef")
	{
		if (!global.cef_runtime_initialized)
		{
			show_debug_message("[TinyCEF RT] Runtime is OFF. Starting...");
			var result = external_call(global.cef_fn_init, width, height);
			
			if (result)
			{
				show_debug_message("[TinyCEF RT] Runtime successfully started!");
				global.cef_runtime_initialized = true;
				var file = file_text_open_write("cef");
				file_text_write_string(file, "1");
				file_text_close(file);
				return true;
			}
			else
			{
				show_debug_message("[TinyCEF RT] Runtime returned an error.");
				global.cef_runtime_initialized = false;
				return false;
			}
		}
		else
		{
			show_debug_message("[TinyCEF RT] RT is already ON.");
			show_debug_message("[TinyCEF RT] RT start process aborted.");
		}
	}
	else
	{
		global.cef_runtime_initialized = true;
		show_debug_message("[TinyCEF RT] RT is already ON.");
		show_debug_message("[TinyCEF RT] RT start process aborted.");
	}
}

function tinycef_shutdown()
{
	show_debug_message("[TinyCEF RT] Shutting TinyCEF Runtime down...");
	file_delete("cef");
	return external_call(global.cef_fn_shutdown);
}

function tinycef_create_browser(width, height)
{
	show_debug_message("[TinyCEF Browser Handler] Creating browser instance...");
	return external_call(global.cef_fn_create_browser, width, height);
}

function tinycef_close_browser()
{
	show_debug_message("[TinyCEF Browser Handler] Closing browser instance...");
	return external_call(global.cef_fn_close_browser);
}

function tinycef_frame_ready()
{
	return external_call(global.cef_fn_frame_ready);
}

// ⭐ CORRIGIDO: Passar ponteiro direto (não converter para string!)
function tinycef_set_target_buffer(buffer_ptr)
{
	return external_call(global.cef_fn_set_target_buffer, buffer_ptr);
}

function tinycef_copy_frame(size)
{
	return external_call(global.cef_fn_copy_frame, size);
}

function tinycef_load_url(url)
{
	show_debug_message("[TinyCEF Browser Handler] Loading URL: " + url);
	return external_call(global.cef_fn_load_url, url);
}

function tinycef_get_url()
{
	return external_call(global.cef_fn_get_url);
}

function tinycef_get_title()
{
	var t = external_call(global.cef_fn_get_title);
	var final_t = "";
	
	if (t == "about:blank")
	{
		final_t = global.systext[global.language][9, 0];
	}
	else
	{
		final_t = t;
	}
	
	return final_t;
}

function tinycef_url_changed()
{
	return external_call(global.cef_fn_url_changed);
}

function tinycef_title_changed()
{
	return external_call(global.cef_fn_title_changed);
}

// Navegação
function tinycef_go_back()
{
	show_debug_message("[TinyCEF Browser Handler] Going back");
	return external_call(global.cef_fn_go_back);
}

function tinycef_go_forward()
{
	show_debug_message("[TinyCEF Browser Handler] Going forward");
	return external_call(global.cef_fn_go_forward);
}

function tinycef_can_go_back()
{
	return external_call(global.cef_fn_can_go_back);
}

function tinycef_can_go_forward()
{
	return external_call(global.cef_fn_can_go_forward);
}

function tinycef_reload()
{
	show_debug_message("[TinyCEF Browser Handler] Reloading page");
	return external_call(global.cef_fn_reload);
}

function tinycef_stop_load()
{
	show_debug_message("[TinyCEF Browser Handler] Stopping load");
	return external_call(global.cef_fn_stop_load);
}

// ⭐ FAVICON RGBA (NOVO)
function tinycef_favicon_changed()
{
	return external_call(global.cef_fn_favicon_changed);
}

function tinycef_get_favicon_width_px()
{
	return external_call(global.cef_fn_get_favicon_width_px);
}

function tinycef_get_favicon_height_px()
{
	return external_call(global.cef_fn_get_favicon_height_px);
}

function tinycef_get_favicon_rgba_size()
{
	return external_call(global.cef_fn_get_favicon_rgba_size);
}

// ⭐ CORRIGIDO: Passar ponteiro direto
function tinycef_copy_favicon_rgba(buffer_ptr, max_size)
{
	return external_call(global.cef_fn_copy_favicon_rgba, buffer_ptr, max_size);
}

function tinycef_store_favicon(tab_index)
{
	show_debug_message("╔════════════════════════════════════════════╗");
	show_debug_message("║  tinycef_store_favicon(" + string(tab_index) + ")");
	show_debug_message("╚════════════════════════════════════════════╝");

	var w = floor(tinycef_get_favicon_width_px());
	var h = floor(tinycef_get_favicon_height_px());
	var size_rgba = floor(tinycef_get_favicon_rgba_size());

	show_debug_message("[FAVICON] 1. Dimensões: " + string(w) + "×" + string(h));
	show_debug_message("[FAVICON] 2. RGBA size: " + string(size_rgba) + " bytes");

	if (w <= 0 || h <= 0 || size_rgba <= 0)
	{
		show_debug_message("[FAVICON] ✗ Sem favicon válido");

		if (surface_exists(global.browser_favicon_surface[tab_index]))
		{
			surface_free(global.browser_favicon_surface[tab_index]);
		}

		global.browser_favicon_surface[tab_index] = -1;
		global.browser_favicon_valid[tab_index] = false;
		return;
	}

	var expected = w * h * 4;
	if (size_rgba != expected)
	{
		show_debug_message("[FAVICON] ✗ Tamanho inesperado!");
		show_debug_message("[FAVICON]    Esperado: " + string(expected));
		show_debug_message("[FAVICON]    Obtido: " + string(size_rgba));

		if (surface_exists(global.browser_favicon_surface[tab_index]))
		{
			surface_free(global.browser_favicon_surface[tab_index]);
		}

		global.browser_favicon_surface[tab_index] = -1;
		global.browser_favicon_valid[tab_index] = false;
		return;
	}

	show_debug_message("[FAVICON] 3. Criando buffer e copiando...");
	var buff = buffer_create(size_rgba, buffer_fixed, 1);
	
	// ⭐ CORRIGIDO: Passar ponteiro direto
	var _ptr = buffer_get_address(buff);
	var copied = tinycef_copy_favicon_rgba(_ptr, size_rgba);

	show_debug_message("[FAVICON] 4. Bytes copiados: " + string(copied));

	if (copied != size_rgba)
	{
		show_debug_message("[FAVICON] ✗ Falha ao copiar completo");
		buffer_delete(buff);

		if (surface_exists(global.browser_favicon_surface[tab_index]))
		{
			surface_free(global.browser_favicon_surface[tab_index]);
		}

		global.browser_favicon_surface[tab_index] = -1;
		global.browser_favicon_valid[tab_index] = false;
		return;
	}

	// Surface source (tamanho real do favicon)
	var surf_src = surface_create(w, h);
	if (!surface_exists(surf_src))
	{
		show_debug_message("[FAVICON] ✗ Falha ao criar surface source");
		buffer_delete(buff);

		if (surface_exists(global.browser_favicon_surface[tab_index]))
		{
			surface_free(global.browser_favicon_surface[tab_index]);
		}

		global.browser_favicon_surface[tab_index] = -1;
		global.browser_favicon_valid[tab_index] = false;
		return;
	}

	// ⭐ Buffer → Surface (GameMaker espera BGRA, C++ já converte!)
	show_debug_message("[FAVICON] 5. buffer_set_surface → surf_src");
	buffer_set_surface(buff, surf_src, 0);

	buffer_delete(buff);

	// Surface final 16×16
	var surf_final = surface_create(16, 16);
	if (!surface_exists(surf_final))
	{
		show_debug_message("[FAVICON] ✗ Falha ao criar surface final");
		surface_free(surf_src);

		if (surface_exists(global.browser_favicon_surface[tab_index]))
		{
			surface_free(global.browser_favicon_surface[tab_index]);
		}

		global.browser_favicon_surface[tab_index] = -1;
		global.browser_favicon_valid[tab_index] = false;
		return;
	}

	show_debug_message("[FAVICON] 6. Escalando para 16×16");
	surface_set_target(surf_final);
	draw_clear_alpha(c_black, 0);
	gpu_set_texfilter(1);
	draw_surface_stretched(surf_src, 0, 0, 16, 16);
	gpu_set_texfilter(0);
	surface_reset_target();

	surface_free(surf_src);

	if (surface_exists(global.browser_favicon_surface[tab_index]))
	{
		surface_free(global.browser_favicon_surface[tab_index]);
	}

	global.browser_favicon_surface[tab_index] = surf_final;
	global.browser_favicon_valid[tab_index] = true;

	show_debug_message("[FAVICON] ✓✓✓ SUCESSO! ✓✓✓");
	show_debug_message("[FAVICON] Surface final: " + string(surf_final));
	show_debug_message("╚════════════════════════════════════════════╝");
}

// Peripheral Input
function tinycef_mouse_move(x, y)
{
	return external_call(global.cef_fn_mouse_move, x, y);
}

function tinycef_mouse_down(x, y, button)
{
	return external_call(global.cef_fn_mouse_down, x, y, button);
}

function tinycef_mouse_up(x, y, button)
{
	return external_call(global.cef_fn_mouse_up, x, y, button);
}

function tinycef_mouse_wheel(x, y, delta)
{
	return external_call(global.cef_fn_mouse_wheel, x, y, delta);
}

function tinycef_key_down(key)
{
	return external_call(global.cef_fn_key_down, key);
}

function tinycef_key_up(key)
{
	return external_call(global.cef_fn_key_up, key);
}

function tinycef_char(code)
{
	return external_call(global.cef_fn_key_char, code);
}

// Tab Handle
function tinycef_tabs_init()
{
	global.browser_tabs = [];
	global.browser_active_index = -1;
	global.browser_max_tabs = 5;
	
	global.browser_favicon_surface = array_create(5, -1);
	global.browser_favicon_valid = array_create(5, false);
}

function tinycef_tabs_new(url, width, height, _layer)
{
	if (array_length(global.browser_tabs) >= global.browser_max_tabs)
	{
		show_debug_message("[TinyCEF Tab Handler] ERRO: Limite de " + string(global.browser_max_tabs) + " abas atingido!");
		return -1;
	}
	
	show_debug_message("[TinyCEF Tab Handler] Criando nova aba: " + url);
	
	var browser_inst = instance_create_layer(global.sur_x, global.cef_y, _layer, obj_tinycef_core);
	
	with (browser_inst)
	{
		cef_url = url;
		visible = false;
	}
	
	var tab = {
		instance: browser_inst,
		url: url,
		title: "Nova Guia",
		loading: true,
	};
	
	array_push(global.browser_tabs, tab);
	var index = array_length(global.browser_tabs) - 1;
	
	if (global.browser_active_index == -1)
	{
		tinycef_tabs_switch(index);
	}
	
	show_debug_message("[TinyCEF Tab Handler] Aba criada no índice " + string(index));
	return index;
}

function tinycef_tabs_switch(index)
{
	if (index < 0 || index >= array_length(global.browser_tabs))
	{
		show_debug_message("[TinyCEF Tab Handler] ERRO: Índice inválido " + string(index));
		return false;
	}
	
	show_debug_message("[TinyCEF Tab Handler] Alternando para aba " + string(index));
	
	for (var i = 0; i < array_length(global.browser_tabs); i++)
	{
		var tab = global.browser_tabs[i];
		if (instance_exists(tab.instance))
		{
			tab.instance.visible = false;
			tab.instance.cef_has_focus = false;
		}
	}
	
	var active_tab = global.browser_tabs[index];
	if (instance_exists(active_tab.instance))
	{
		active_tab.instance.visible = true;
		active_tab.instance.cef_has_focus = true;
		global.browser_active_index = index;
		
		show_debug_message("[TinyBox Tabs] Aba ativada: " + active_tab.title);
		return true;
	}
	
	return false;
}

function tinycef_tabs_close(index)
{
	if (index < 0 || index >= array_length(global.browser_tabs))
	{
		return false;
	}

	var tab_count = array_length(global.browser_tabs);

	if (tab_count == 1)
	{
		show_debug_message("[TinyBox Tabs] Última aba - indo para about:blank");

		var tab = global.browser_tabs[0];

		if (instance_exists(tab.instance))
		{
			with (tab.instance)
			{
				tinycef_load_url("about:blank");
				cef_url = "about:blank";
			}
		}

		tab.url = "about:blank";
		tab.title = "Nova Guia";

		if (surface_exists(global.browser_favicon_surface[0]))
		{
			surface_free(global.browser_favicon_surface[0]);
		}

		global.browser_favicon_surface[0] = -1;
		global.browser_favicon_valid[0] = false;

		return true;
	}

	show_debug_message("[TinyBox Tabs] Fechando aba " + string(index));

	var tab = global.browser_tabs[index];

	if (instance_exists(tab.instance))
	{
		with (tab.instance)
		{
			tinycef_close_browser();
			instance_destroy();
		}
	}

	if (surface_exists(global.browser_favicon_surface[index]))
	{
		surface_free(global.browser_favicon_surface[index]);
	}

	array_delete(global.browser_tabs, index, 1);
	array_delete(global.browser_favicon_surface, index, 1);
	array_delete(global.browser_favicon_valid, index, 1);

	if (global.browser_active_index == index)
	{
		var new_index = max(0, index - 1);
		tinycef_tabs_switch(new_index);
	}
	else if (global.browser_active_index > index)
	{
		global.browser_active_index--;
	}

	show_debug_message("[TinyBox Tabs] Aba fechada. Restantes: " + string(array_length(global.browser_tabs)));
	return true;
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

	for (var i = 0; i < array_length(global.browser_tabs); i++)
	{
		if (global.browser_tabs[i].instance == browser_instance)
		{
			idx = i;
			break;
		}
	}

	if (idx < 0)
	{
		return;
	}

	var tab = global.browser_tabs[idx];

	if (tinycef_url_changed())
	{
		tab.url = tinycef_get_url();
		show_debug_message("[TinyBox Tabs] URL atualizada na aba " + string(idx) + ": " + tab.url);
	}

	if (tinycef_title_changed())
	{
		tab.title = tinycef_get_title();
		show_debug_message("[TinyBox Tabs] Título atualizado na aba " + string(idx) + ": " + tab.title);
	}

	if (tinycef_favicon_changed())
	{
		show_debug_message("[TinyBox Tabs] Favicon mudou na aba " + string(idx));
		tinycef_store_favicon(idx);
	}
}

function tinycef_tabs_cleanup()
{
	show_debug_message("[TinyCEF Tabs] Limpando sistema...");

	for (var i = 0; i < array_length(global.browser_tabs); i++)
	{
		var tab = global.browser_tabs[i];

		if (instance_exists(tab.instance))
		{
			with (tab.instance)
			{
				tinycef_close_browser();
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

	show_debug_message("[TinyCEF Tabs] Cleanup completo");
}
