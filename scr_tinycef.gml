// ========================================
// SCRIPT: scr_tinycef - Funções do TinyCEF
// ========================================

function tinycef_init(width, height)
{
    if (!global.cef_runtime_initialized)
    {
        #macro DLL "TinyCEF.dll"
    
        show_debug_message("[GML] tinycef_init - Definindo funções externas...");
    
        // Define funções externas usando TinyCEF.dll
        global.cef_fn_init = external_define(DLL, "tinycef_init", dll_cdecl, ty_real, 2, ty_real, ty_real);
        global.cef_fn_create_browser = external_define(DLL, "tinycef_create_browser", dll_cdecl, ty_real, 2, ty_real, ty_real);
        global.cef_fn_close_browser = external_define(DLL, "tinycef_close_browser", dll_cdecl, ty_real, 0);
        global.cef_fn_load_url = external_define(DLL, "tinycef_load_url", dll_cdecl, ty_real, 1, ty_string);
        global.cef_fn_set_target_buffer = external_define(DLL, "tinycef_set_target_buffer", dll_cdecl, ty_real, 1, ty_string);
        global.cef_fn_copy_frame = external_define(DLL, "tinycef_copy_frame", dll_cdecl, ty_real, 1, ty_real);
        global.cef_fn_frame_ready = external_define(DLL, "tinycef_frame_ready", dll_cdecl, ty_real, 0);
        global.cef_fn_do_message_loop = external_define(DLL, "tinycef_do_message_loop_work", dll_cdecl, ty_real, 0);
        global.cef_fn_shutdown = external_define(DLL, "tinycef_shutdown", dll_cdecl, ty_real, 0);
    
        // Mouse
        global.cef_fn_mouse_move = external_define(DLL, "tinycef_mouse_move", dll_cdecl, ty_real, 2, ty_real, ty_real);
        global.cef_fn_mouse_down = external_define(DLL, "tinycef_mouse_down", dll_cdecl, ty_real, 3, ty_real, ty_real, ty_real);
        global.cef_fn_mouse_up = external_define(DLL, "tinycef_mouse_up", dll_cdecl, ty_real, 3, ty_real, ty_real, ty_real);
        global.cef_fn_mouse_wheel = external_define(DLL, "tinycef_mouse_wheel", dll_cdecl, ty_real, 3, ty_real, ty_real, ty_real);
    
        // Teclado
        global.cef_fn_key_down = external_define(DLL, "tinycef_key_down", dll_cdecl, ty_real, 1, ty_real);
        global.cef_fn_key_up = external_define(DLL, "tinycef_key_up", dll_cdecl, ty_real, 1, ty_real);
        global.cef_fn_key_char = external_define(DLL, "tinycef_char", dll_cdecl, ty_real, 1, ty_real);
        
        // URL e Título
        global.cef_fn_get_url = external_define(DLL, "tinycef_get_url", dll_cdecl, ty_string, 0);
        global.cef_fn_get_title = external_define(DLL, "tinycef_get_title", dll_cdecl, ty_string, 0);
        global.cef_fn_url_changed = external_define(DLL, "tinycef_url_changed", dll_cdecl, ty_real, 0);
        global.cef_fn_title_changed = external_define(DLL, "tinycef_title_changed", dll_cdecl, ty_real, 0);
    
        show_debug_message("[GML] tinycef_init - Inicializando CEF...");
    
        // Inicializa o CEF (runtime + primeiro browser)
        var result = external_call(global.cef_fn_init, width, height);
    
        if (result == 1.0)
        {
            show_debug_message("[GML] tinycef_init - Sucesso!");
            global.cef_runtime_initialized = true;
            return true;
        }
        else
        {
            show_debug_message("[GML] tinycef_init - FALHOU!");
            return false;
        }
    }
    else
    {
        show_debug_message("[GML] tinycef_init - CEF já inicializado, criando browser");
        return tinycef_create_browser(width, height);
    }
}

// Criar novo browser (sem reinicializar CEF)
function tinycef_create_browser(width, height)
{
    show_debug_message("[GML] tinycef_create_browser - Criando novo browser...");
    return external_call(global.cef_fn_create_browser, width, height);
}

// Fechar browser atual (mantém CEF runtime ativo)
function tinycef_close_browser()
{
    show_debug_message("[GML] tinycef_close_browser - Fechando browser...");
    return external_call(global.cef_fn_close_browser);
}

// Wrappers
function tinycef_do_message_loop()
{
    return external_call(global.cef_fn_do_message_loop);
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
    show_debug_message("[GML] tinycef_load_url - " + url);
    return external_call(global.cef_fn_load_url, url);
}

function tinycef_shutdown()
{
    show_debug_message("[GML] tinycef_shutdown");
    return external_call(global.cef_fn_shutdown);
}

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

// URL e Título
function tinycef_get_url()
{
    return external_call(global.cef_fn_get_url);
}

function tinycef_get_title()
{
    return external_call(global.cef_fn_get_title);
}

function tinycef_url_changed()
{
    return external_call(global.cef_fn_url_changed);
}

function tinycef_title_changed()
{
    return external_call(global.cef_fn_title_changed);
}

// ========================================
// SISTEMA DE ABAS - TINYBOX BROWSER
// ========================================

/// Inicializar no Game Start ou objeto persistente
function tinybox_browser_init()
{
    // Lista de abas
    global.browser_tabs = ds_list_create();
    global.browser_active_tab = -1;
    
    // Contador de IDs únicos
    global.browser_tab_id_counter = 0;
    
    // CEF runtime inicializado?
    if (!variable_global_exists("cef_runtime_initialized"))
    {
        global.cef_runtime_initialized = false;
    }
    
    show_debug_message("[TinyBox Browser] Sistema de abas inicializado");
}

/// Criar nova aba
function tinybox_browser_new_tab(url, _x, _y, _width, _height)
{
    show_debug_message("[TinyBox Browser] Criando nova aba: " + url);
    
    // Criar instância do browser
    var inst = instance_create_depth(_x, _y, -1000, obj_tinycef_core);
    
    with (inst)
    {
        // Configurar tamanho
        cef_width = _width;
        cef_height = _height;
        cef_url = url;
        
        // Inicializar CEF se necessário
        if (!global.cef_runtime_initialized)
        {
            show_debug_message("[TinyBox Browser] Primeira aba - inicializando CEF runtime");
            if (tinycef_init(cef_width, cef_height))
            {
                global.cef_runtime_initialized = true;
                cef_initialized = true;
                alarm[0] = 8; // Carregar URL
            }
        }
        else
        {
            // CEF já inicializado, apenas criar browser
            show_debug_message("[TinyBox Browser] Criando browser para nova aba");
            if (tinycef_create_browser(cef_width, cef_height))
            {
                cef_initialized = true;
                alarm[0] = 8; // Carregar URL
            }
        }
        
        // Esconder por padrão (só a aba ativa fica visível)
        visible = false;
    }
    
    // Criar estrutura da aba
    var tab = {
        id: global.browser_tab_id_counter++,
        instance: inst,
        url: url,
        title: "Nova Aba",
        favicon: -1,
        loading: true
    };
    
    // Adicionar à lista
    ds_list_add(global.browser_tabs, tab);
    var tab_index = ds_list_size(global.browser_tabs) - 1;
    
    // Se é a primeira aba, ativar
    if (global.browser_active_tab == -1)
    {
        tinybox_browser_switch_tab(tab_index);
    }
    
    show_debug_message("[TinyBox Browser] Aba criada - Index: " + string(tab_index));
    return tab_index;
}

/// Alternar para aba específica
function tinybox_browser_switch_tab(tab_index)
{
    if (tab_index < 0 || tab_index >= ds_list_size(global.browser_tabs))
    {
        show_debug_message("[TinyBox Browser] Índice de aba inválido: " + string(tab_index));
        return false;
    }
    
    show_debug_message("[TinyBox Browser] Alternando para aba: " + string(tab_index));
    
    // Esconder todas as abas
    for (var i = 0; i < ds_list_size(global.browser_tabs); i++)
    {
        var tab = global.browser_tabs[| i];
        if (instance_exists(tab.instance))
        {
            tab.instance.visible = false;
            tab.instance.cef_has_focus = false;
        }
    }
    
    // Mostrar aba ativa
    var active_tab = global.browser_tabs[| tab_index];
    if (instance_exists(active_tab.instance))
    {
        active_tab.instance.visible = true;
        active_tab.instance.cef_has_focus = true;
        global.browser_active_tab = tab_index;
        
        show_debug_message("[TinyBox Browser] Aba ativada: " + active_tab.title);
        return true;
    }
    
    return false;
}

/// Fechar aba
function tinybox_browser_close_tab(tab_index)
{
    if (tab_index < 0 || tab_index >= ds_list_size(global.browser_tabs))
    {
        return false;
    }
    
    show_debug_message("[TinyBox Browser] Fechando aba: " + string(tab_index));
    
    var tab = global.browser_tabs[| tab_index];
    
    // Destruir browser
    if (instance_exists(tab.instance))
    {
        with (tab.instance)
        {
            tinycef_close_browser();
            instance_destroy();
        }
    }
    
    // Remover da lista
    ds_list_delete(global.browser_tabs, tab_index);
    
    // Ajustar aba ativa
    if (global.browser_active_tab == tab_index)
    {
        // Se fechou a aba ativa, ativar a anterior ou próxima
        if (ds_list_size(global.browser_tabs) > 0)
        {
            var new_index = max(0, tab_index - 1);
            tinybox_browser_switch_tab(new_index);
        }
        else
        {
            global.browser_active_tab = -1;
        }
    }
    else if (global.browser_active_tab > tab_index)
    {
        // Ajustar índice se fechou aba antes da ativa
        global.browser_active_tab--;
    }
    
    show_debug_message("[TinyBox Browser] Aba fechada. Abas restantes: " + string(ds_list_size(global.browser_tabs)));
    return true;
}

/// Obter aba ativa
function tinybox_browser_get_active_tab()
{
    if (global.browser_active_tab >= 0 && global.browser_active_tab < ds_list_size(global.browser_tabs))
    {
        return global.browser_tabs[| global.browser_active_tab];
    }
    return undefined;
}

/// Obter número de abas
function tinybox_browser_tab_count()
{
    return ds_list_size(global.browser_tabs);
}

/// Navegar na aba atual
function tinybox_browser_navigate(url)
{
    var tab = tinybox_browser_get_active_tab();
    if (tab != undefined && instance_exists(tab.instance))
    {
        with (tab.instance)
        {
            tinycef_load_url(url);
            cef_url = url;
        }
        tab.url = url;
        tab.loading = true;
        
        show_debug_message("[TinyBox Browser] Navegando: " + url);
        return true;
    }
    return false;
}

/// Atualizar título da aba
function tinybox_browser_set_tab_title(tab_index, title)
{
    if (tab_index >= 0 && tab_index < ds_list_size(global.browser_tabs))
    {
        var tab = global.browser_tabs[| tab_index];
        tab.title = title;
        return true;
    }
    return false;
}

/// Atualizar dados da aba atual (chamar no Step do obj_tinycef_core)
function tinybox_browser_update_tab_info()
{
    // Verificar se URL mudou
    if (tinycef_url_changed())
    {
        var new_url = tinycef_get_url();
        
        // Encontrar qual aba corresponde a esta instância
        for (var i = 0; i < ds_list_size(global.browser_tabs); i++)
        {
            var tab = global.browser_tabs[| i];
            if (tab.instance == id)
            {
                tab.url = new_url;
                show_debug_message("[TinyBox Browser] URL atualizada na aba " + string(i) + ": " + new_url);
                break;
            }
        }
    }
    
    // Verificar se título mudou
    if (tinycef_title_changed())
    {
        var new_title = tinycef_get_title();
        
        // Encontrar qual aba corresponde a esta instância
        for (var i = 0; i < ds_list_size(global.browser_tabs); i++)
        {
            var tab = global.browser_tabs[| i];
            if (tab.instance == id)
            {
                tab.title = new_title;
                show_debug_message("[TinyBox Browser] Título atualizado na aba " + string(i) + ": " + new_title);
                break;
            }
        }
    }
}

/// Limpar todas as abas (Game End)
function tinybox_browser_cleanup()
{
    show_debug_message("[TinyBox Browser] Limpando sistema de abas...");
    
    // Fechar todas as abas
    for (var i = ds_list_size(global.browser_tabs) - 1; i >= 0; i--)
    {
        tinybox_browser_close_tab(i);
    }
    
    // Destruir lista
    if (ds_exists(global.browser_tabs, ds_type_list))
    {
        ds_list_destroy(global.browser_tabs);
    }
    
    // Shutdown do CEF
    if (global.cef_runtime_initialized)
    {
        tinycef_shutdown();
        global.cef_runtime_initialized = false;
    }
    
    show_debug_message("[TinyBox Browser] Cleanup completo");
}
