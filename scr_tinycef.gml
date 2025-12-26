//DLL e Runtime
function tinycef_start_dll()
{
	show_debug_message("[TinyCEF DLL - V1.14.2 | CEF 143.0.13]");
	show_debug_message("[TinyCEF DLL] Starting TinyCEF DLL...");
	
	//Define a macro que aponta pra DLL
	#macro DLL "TinyCEF.dll"
	
				/* ~ Agora inicia-se o processo de definição dos exports da DLL em si. ~ */

	//Inicializador
	global.cef_fn_init = 
	external_define(DLL, "tinycef_init", dll_cdecl, ty_real, 2, ty_real, ty_real);
	
	
	//Locales
	global.cef_fn_set_locale = 
	external_define(DLL, "tinycef_set_locale", dll_cdecl, ty_real, 1, ty_string);
	
	
	//Framerate
	global.cef_fn_set_framerate = 
	external_define(DLL, "tinycef_set_framerate", dll_cdecl, ty_real, 1, ty_real);
	
	
	//Criador e fechador de browser 
	global.cef_fn_create_browser = 
	external_define(DLL, "tinycef_create_browser", dll_cdecl, ty_real, 2, ty_real, ty_real);
	
	global.cef_fn_close_browser = 
	external_define(DLL, "tinycef_close_browser", dll_cdecl, ty_real, 0);
	
	
	//Processamento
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
    
	
	// Navegação (NOVO)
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
	
	
    // Favicon
    global.cef_fn_favicon_changed = 
	external_define(DLL, "tinycef_favicon_changed", dll_cdecl, ty_real, 0);
    
	global.cef_fn_get_favicon_size = 
	external_define(DLL, "tinycef_get_favicon_size", dll_cdecl, ty_real, 0);
    
	global.cef_fn_copy_favicon = 
	external_define(DLL, "tinycef_copy_favicon", dll_cdecl, ty_real, 2, ty_string, ty_real);
	
	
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
	
	
	//Shutdown
	global.cef_fn_shutdown = 
	external_define(DLL, "tinycef_shutdown", dll_cdecl, ty_real, 0);
	
	show_debug_message("[TinyCEF-DLL] TinyCEF DLL Started!");
}

function tinycef_set_locale(locale) // Definir locale (DEVE ser chamado ANTES de tinycef_init!)
{
    show_debug_message("[TinyCEF RT] Predefining CEF Locale...")
	if (!variable_global_exists("cef_fn_set_locale"))
    {
        show_debug_message("[TinyCEF RT] FATAL ERROR! TinyCEF DLL not initialized.");
		show_debug_message("[TinyCEF RT] Aborting Locale definition.");
        return false;
    }
    else
	{
	    show_debug_message("[TinyCEF RT] Locale \"" + locale + "\" was set.");
	    return external_call(global.cef_fn_set_locale, locale);
	}
}

function tinycef_set_framerate(fr)
{
    show_debug_message("[TinyCEF Browser Handler] Setting framerate: " + string(fr));
    return external_call(global.cef_fn_set_framerate, fr);
}

function tinycef_init(width, height)
{
    // Inicializa o CEF (runtime + primeiro browser)
	show_debug_message("[TinyCEF RT] TinyCEF Runtime Initialization called.")
	show_debug_message("[TinyCEF RT] Checking Runtime status...");
	
	if !file_exists("cef")
	{
		if(!global.cef_runtime_initialized)
		{
			//Runtime is offline, then, try to start it
			show_debug_message("[TinyCEF RT] Runtime is OFF. Starting...");
			var result = external_call(global.cef_fn_init, width, height);
		
			if(result)
			{
				//Success
				show_debug_message("[TinyCEF RT] Runtime successfully started!");
				global.cef_runtime_initialized = true;
				var file = file_text_open_write("cef");
				file_text_write_string(file,"1");
				file_text_close(file);
				return true;
			}
			else
			{
				//Fail
				show_debug_message("[TinyCEF RT] Runtime returned an error.");
				global.cef_runtime_initialized = false;
				return false;
			}
		}
		else
		{
			//Runtime is already online, so, aborting 
			show_debug_message("[TinyCEF RT] Something tried to start RT, but RT is already ON.");
			show_debug_message("[TinyCEF RT] RT start process aborted.");
		}
	}
	else
	{
		global.cef_runtime_initialized = true;
		show_debug_message("[TinyCEF RT] Something tried to start RT, but RT is already ON.");
		show_debug_message("[TinyCEF RT] RT start process aborted.");
	}
}

function tinycef_shutdown()
{
    show_debug_message("[TinyCEF RT] Shutting TinyCEF Runtime down...");
	file_delete("cef");
    return external_call(global.cef_fn_shutdown);
}

//Browser Handle
function tinycef_create_browser(width, height) //Criar novo browser (sem reinicializar CEF)
{
    show_debug_message("[TinyCEF Browser Handler] Creating browser instance...");
    return external_call(global.cef_fn_create_browser, width, height);
}

function tinycef_close_browser() //Fechar browser atual (mantém CEF runtime ativo)
{
    show_debug_message("[TinyCEF Browser Handler] Closing browser instance...");
    return external_call(global.cef_fn_close_browser);
}

function tinycef_frame_ready()
{
    return external_call(global.cef_fn_frame_ready);
}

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
	if t == "about:blank"
	{
		//Nova Guia
		final_t = global.systext[global.language][9,0];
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

// ========== NAVEGAÇÃO (NOVO) ==========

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

// ========== FIM NAVEGAÇÃO ==========

function tinycef_favicon_changed()
{
    return external_call(global.cef_fn_favicon_changed);
}

function tinycef_get_favicon_size()
{
    return external_call(global.cef_fn_get_favicon_size);
}

function tinycef_copy_favicon(buffer_ptr, max_size)
{
    return external_call(global.cef_fn_copy_favicon, buffer_ptr, max_size);
}

function tinycef_store_favicon(tab_index)
{
    show_debug_message("╔════════════════════════════════════════════╗");
    show_debug_message("║  tinycef_store_favicon(" + string(tab_index) + ")");
    show_debug_message("╚════════════════════════════════════════════╝");

    var size = tinycef_get_favicon_size();
    show_debug_message("[FAVICON] 1. Tamanho obtido: " + string(size) + " bytes");

    if (size <= 0)
    {
        show_debug_message("[FAVICON] ✗ Sem favicon (size <= 0)");

        if (surface_exists(global.browser_favicon_surface[tab_index]))
        {
            surface_free(global.browser_favicon_surface[tab_index]);
        }

        global.browser_favicon_surface[tab_index] = -1;
        global.browser_favicon_valid[tab_index] = false;
        return;
    }

    show_debug_message("[FAVICON] 2. Criando buffer de " + string(size) + " bytes");
    var buff = buffer_create(size, buffer_fixed, 1);
    var _ptr = buffer_get_address(buff);

    show_debug_message("[FAVICON] 3. Copiando dados da DLL...");
    var copied = tinycef_copy_favicon(_ptr, size);
    show_debug_message("[FAVICON] 4. Bytes copiados: " + string(copied));

    if (copied <= 0)
    {
        show_debug_message("[FAVICON] ✗ Falha ao copiar");
        buffer_delete(buff);

        if (surface_exists(global.browser_favicon_surface[tab_index]))
        {
            surface_free(global.browser_favicon_surface[tab_index]);
        }

        global.browser_favicon_surface[tab_index] = -1;
        global.browser_favicon_valid[tab_index] = false;
        return;
    }

    // ⭐ CRÍTICO: como a DLL escreveu direto na memória, o GM não atualiza o "used size".
    // buffer_save() salva o "used size", então precisamos setar manualmente.
    buffer_set_used_size(buff, copied);

    buffer_seek(buff, buffer_seek_start, 0);

    var sig = [];
    for (var i = 0; i < 8; i++)
    {
        sig[i] = buffer_read(buff, buffer_u8);
    }

    show_debug_message("[FAVICON] 5. Assinatura PNG completa:");
    show_debug_message("       [0-3]: " + string(sig[0]) + "," + string(sig[1]) + "," +
                      string(sig[2]) + "," + string(sig[3]));
    show_debug_message("       [4-7]: " + string(sig[4]) + "," + string(sig[5]) + "," +
                      string(sig[6]) + "," + string(sig[7]));
    show_debug_message("       Esperado: 137,80,78,71,13,10,26,10");

    if (sig[0] != 137 || sig[1] != 80 || sig[2] != 78 || sig[3] != 71 ||
        sig[4] != 13  || sig[5] != 10 || sig[6] != 26 || sig[7] != 10)
    {
        show_debug_message("[FAVICON] ✗ Assinatura PNG inválida!");
        buffer_delete(buff);

        if (surface_exists(global.browser_favicon_surface[tab_index]))
        {
            surface_free(global.browser_favicon_surface[tab_index]);
        }

        global.browser_favicon_surface[tab_index] = -1;
        global.browser_favicon_valid[tab_index] = false;
        return;
    }

    show_debug_message("[FAVICON]    ✓ Assinatura PNG completa e válida!");

    buffer_seek(buff, buffer_seek_start, 16);

    var width = (buffer_read(buff, buffer_u8) << 24) |
                (buffer_read(buff, buffer_u8) << 16) |
                (buffer_read(buff, buffer_u8) << 8)  |
                 buffer_read(buff, buffer_u8);

    var height = (buffer_read(buff, buffer_u8) << 24) |
                 (buffer_read(buff, buffer_u8) << 16) |
                 (buffer_read(buff, buffer_u8) << 8)  |
                  buffer_read(buff, buffer_u8);

    show_debug_message("[FAVICON] 6. Dimensões do PNG: " + string(width) + "×" + string(height));

    var bit_depth = buffer_read(buff, buffer_u8);
    var color_type = buffer_read(buff, buffer_u8);

    show_debug_message("[FAVICON] 7. Bit depth: " + string(bit_depth));
    // show_debug_message("[FAVICON] 8. Color type: " + string(color_type));

    buffer_seek(buff, buffer_seek_start, 0);

    var temp_filename = "temp_favicon_" + string(tab_index) + ".png";
    show_debug_message("[FAVICON] 9. Salvando: " + temp_filename);

    buffer_save(buff, temp_filename);
    buffer_delete(buff);

    if (!file_exists(temp_filename))
    {
        show_debug_message("[FAVICON] ✗ Arquivo não foi criado!");

        if (surface_exists(global.browser_favicon_surface[tab_index]))
        {
            surface_free(global.browser_favicon_surface[tab_index]);
        }

        global.browser_favicon_surface[tab_index] = -1;
        global.browser_favicon_valid[tab_index] = false;
        return;
    }

    var file_size = 0;
    var test_buff = buffer_load(temp_filename);
    if (test_buff != -1)
    {
        file_size = buffer_get_size(test_buff);
        buffer_delete(test_buff);
    }

    show_debug_message("[FAVICON] 10. Arquivo criado! Tamanho: " + string(file_size) + " bytes");

    if (file_size != copied)
    {
        show_debug_message("[FAVICON] ⚠️ AVISO: Tamanho do arquivo difere do copiado!");
        show_debug_message("[FAVICON]    Copiado: " + string(copied) + " bytes");
        show_debug_message("[FAVICON]    Obtido: " + string(file_size) + " bytes");
    }

    show_debug_message("[FAVICON] 11. Tentando carregar sprite...");

    var temp_sprite = -1;

    show_debug_message("[FAVICON]     Tentativa 1: sprite_add(removeback=false, smooth=false)");
    temp_sprite = sprite_add(temp_filename, 0, false, false, 0, 0);

    if (temp_sprite == -1)
    {
        show_debug_message("[FAVICON]     Tentativa 2: sprite_add(removeback=true, smooth=false)");
        temp_sprite = sprite_add(temp_filename, 0, true, false, 0, 0);
    }

    if (temp_sprite == -1)
    {
        show_debug_message("[FAVICON]     Tentativa 3: sprite_add(removeback=false, smooth=true)");
        temp_sprite = sprite_add(temp_filename, 0, false, true, 0, 0);
    }

    if (temp_sprite == -1)
    {
        show_debug_message("[FAVICON] ✗ TODAS as tentativas de sprite_add() falharam!");
        show_debug_message("[FAVICON] ✗ O arquivo PNG está corrompido ou em formato não suportado");
        show_debug_message("[FAVICON]    → Arquivo salvo em: " + temp_filename);

        if (surface_exists(global.browser_favicon_surface[tab_index]))
        {
            surface_free(global.browser_favicon_surface[tab_index]);
        }

        global.browser_favicon_surface[tab_index] = -1;
        global.browser_favicon_valid[tab_index] = false;
        return;
    }

    show_debug_message("[FAVICON] 12. ✓ Sprite carregado: ID=" + string(temp_sprite));
    show_debug_message("[FAVICON]     Dimensões: " +
                      string(sprite_get_width(temp_sprite)) + "×" +
                      string(sprite_get_height(temp_sprite)));

    var surf = surface_create(16, 16);

    if (!surface_exists(surf))
    {
        show_debug_message("[FAVICON] ✗ Falha ao criar surface!");
        sprite_delete(temp_sprite);
        file_delete(temp_filename);

        if (surface_exists(global.browser_favicon_surface[tab_index]))
        {
            surface_free(global.browser_favicon_surface[tab_index]);
        }

        global.browser_favicon_surface[tab_index] = -1;
        global.browser_favicon_valid[tab_index] = false;
        return;
    }

    show_debug_message("[FAVICON] 13. Desenhando sprite → surface...");
    surface_set_target(surf);
    draw_clear_alpha(c_black, 0);
	gpu_set_texfilter(1);
    draw_sprite_stretched(temp_sprite, 0, 0, 0, 16, 16);
	gpu_set_texfilter(0);
    surface_reset_target();

    sprite_delete(temp_sprite);
    file_delete(temp_filename);
    show_debug_message("[FAVICON] 14. Sprite e arquivo temporário deletados");

    if (surface_exists(global.browser_favicon_surface[tab_index]))
    {
        surface_free(global.browser_favicon_surface[tab_index]);
    }

    global.browser_favicon_surface[tab_index] = surf;
    global.browser_favicon_valid[tab_index] = true;

    show_debug_message("[FAVICON] ✓✓✓ SUCESSO! ✓✓✓");
    show_debug_message("[FAVICON] Surface: " + string(surf));
    show_debug_message("╚════════════════════════════════════════════╝");
}


//Peripheral Input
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

//Tab Handle
function tinycef_tabs_init()
{
    global.browser_tabs = [];
    global.browser_active_index = -1;
    global.browser_max_tabs = 5;
	
	// Novos arrays para superfícies de favicon
    global.browser_favicon_surface = array_create(5, -1);
    global.browser_favicon_valid = array_create(5, false);
}

function tinycef_tabs_reinit_locale(locale, w, h) // Reinicializar todas as abas com novo locale
{
    show_debug_message("[TinyBox Tabs] Reinicializando abas com locale: " + locale);
    
    // Salvar estado das abas atuais
    var saved_tabs = [];
    for (var i = 0; i < array_length(global.browser_tabs); i++)
    {
        var tab = global.browser_tabs[i];
        array_push(saved_tabs, {
            url: tab.url,
            title: tab.title
        });
    }
    
    var active_index = global.browser_active_index;
    
    // Limpar abas atuais (fecha browsers, mas mantém CEF runtime ativo)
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
        
        if (surface_exists(global.browser_favicon_surface[i]))
        {
            surface_free(global.browser_favicon_surface[i]);
        }
    }
    
    // Resetar sistema de abas
    global.browser_tabs = [];
    global.browser_active_index = -1;
    global.browser_favicon_surface = array_create(5, -1);
    global.browser_favicon_valid = array_create(5, false);
    
    // AVISO: O locale só será aplicado nas NOVAS abas criadas APÓS a próxima reinicialização do GAME
    // Não é possível mudar o locale em runtime, pois o CEF já está inicializado
    show_debug_message("[TinyCEF Tab Handler] ATENÇÃO: Locale '" + locale + "' será aplicado apenas após reiniciar o aplicativo!");
    show_debug_message("[TinyCEF Tab Handler] Definindo novo locale para próxima inicialização...");
    
    // Salvar locale para próximo tinycef_init (deve ser feito pelo usuário antes de reiniciar o game)
    tinycef_set_locale(locale);
    
    // Recriar abas (ainda com locale antigo, pois CEF runtime não foi reiniciado)
    for (var i = 0; i < array_length(saved_tabs); i++)
    {
        var saved = saved_tabs[i];
        tinycef_tabs_new(saved.url, w, h);
    }
    
    // Reativar aba que estava ativa
    if (active_index >= 0 && active_index < array_length(global.browser_tabs))
    {
        tinycef_tabs_switch(active_index);
    }
    
    show_debug_message("[TinyCEF Tab Handler] Abas recriadas. Locale será efetivado após reiniciar o game.");
    return true;
}

function tinycef_tabs_new(url, width, height, _layer) //Criar nova aba
{
    // Verificar limite de abas
    if (array_length(global.browser_tabs) >= global.browser_max_tabs)
    {
        show_debug_message("[TinyCEF Tab Handler] ERRO: Limite de " + string(global.browser_max_tabs) + " abas atingido!");
        return -1;
    }
    
    show_debug_message("[TinyCEF Tab Handler] Criando nova aba: " + url);
    
    // Criar instância do browser
    var browser_inst = instance_create_layer(global.sur_x, global.cef_y, _layer, obj_tinycef_core);
    
    with (browser_inst)
    {
        cef_url = url;
        visible = false; // Escondido por padrão
    }
    
    // Estrutura da aba
    var tab = {
        instance: browser_inst,
        url: url,
        title: "Nova Guia",
        loading: true,
    };
    
    // Adicionar ao array
    array_push(global.browser_tabs, tab);
    var index = array_length(global.browser_tabs) - 1;
    
    // Se é a primeira aba, ativar
    if (global.browser_active_index == -1)
    {
        tinycef_tabs_switch(index);
    }
    
    show_debug_message("[TinyCEF Tab Handler] Aba criada no índice " + string(index));
    return index;
}

function tinycef_tabs_switch(index) //Alternar para aba
{
    if (index < 0 || index >= array_length(global.browser_tabs))
    {
        show_debug_message("[TinyCEF Tab Handler] ERRO: Índice inválido " + string(index));
        return false;
    }
    show_debug_message("[TinyCEF Tab Handler] Alternando para aba " + string(index));
    
    // Esconder todas
    for (var i = 0; i < array_length(global.browser_tabs); i++)
    {
        var tab = global.browser_tabs[i];
        if (instance_exists(tab.instance))
        {
            tab.instance.visible = false;
            tab.instance.cef_has_focus = false;
        }
    }
    
    // Mostrar aba ativa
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

function tinycef_tabs_close(index) //Fechar aba
{
    if (index < 0 || index >= array_length(global.browser_tabs))
    {
        return false;
    }

    var tab_count = array_length(global.browser_tabs);

    // Última aba → limpar e voltar ao blank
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

        // Limpar surface do favicon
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

    // Destruir browser
    if (instance_exists(tab.instance))
    {
        with (tab.instance)
        {
            tinycef_close_browser();
            instance_destroy();
        }
    }

    // Destruir surface de favicon
    if (surface_exists(global.browser_favicon_surface[index]))
    {
        surface_free(global.browser_favicon_surface[index]);
    }

    // Remover do array
    array_delete(global.browser_tabs, index, 1);
    array_delete(global.browser_favicon_surface, index, 1);
    array_delete(global.browser_favicon_valid, index, 1);

    // Ajustar aba ativa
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

function tinycef_tabs_get_active() // Obter aba ativa
{
    if (global.browser_active_index >= 0 && global.browser_active_index < array_length(global.browser_tabs))
    {
        return global.browser_tabs[global.browser_active_index];
    }
    return undefined;
}

function tinycef_tabs_count() //Contar abas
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

    // Fechar todas as abas existentes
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

    // Liberar superfícies de favicon
    for (var i = 0; i < array_length(global.browser_favicon_surface); i++)
    {
        if (surface_exists(global.browser_favicon_surface[i]))
        {
            surface_free(global.browser_favicon_surface[i]);
        }
    }

    // Reset total do sistema
    global.browser_tabs = [];
    global.browser_active_index = -1;

    global.browser_favicon_surface = array_create(5, -1);
    global.browser_favicon_valid   = array_create(5, false);

    show_debug_message("[TinyCEF Tabs] Cleanup completo");
}
