function tinybox_tabs_init()
{
    global.browser_tabs = [];
    global.browser_active_index = -1;
    global.browser_max_tabs = 5;
    
    show_debug_message("[TinyBox Tabs] Sistema inicializado - Máximo de " + string(global.browser_max_tabs) + " abas");
}

// Criar nova aba
function tinybox_tabs_new(url, x_pos, y_pos, width, height)
{
    // Verificar limite de abas
    if (array_length(global.browser_tabs) >= global.browser_max_tabs)
    {
        show_debug_message("[TinyBox Tabs] ERRO: Limite de " + string(global.browser_max_tabs) + " abas atingido!");
        return -1;
    }
    
    show_debug_message("[TinyBox Tabs] Criando nova aba: " + url);
    
    // Criar instância do browser
    var browser_inst = instance_create_depth(x_pos, y_pos, -1000, obj_tinycef_core);
    
    with (browser_inst)
    {
        cef_width = width;
        cef_height = height;
        cef_url = url;
        cef_x = x_pos;
        cef_y = y_pos;
        visible = false; // Escondido por padrão
    }
    
    // Estrutura da aba
    var tab = {
        instance: browser_inst,
        url: url,
        title: "Nova Aba",
        loading: true
    };
    
    // Adicionar ao array
    array_push(global.browser_tabs, tab);
    var index = array_length(global.browser_tabs) - 1;
    
    // Se é a primeira aba, ativar
    if (global.browser_active_index == -1)
    {
        tinybox_tabs_switch(index);
    }
    
    show_debug_message("[TinyBox Tabs] Aba criada no índice " + string(index));
    return index;
}

// Alternar para aba
function tinybox_tabs_switch(index)
{
    if (index < 0 || index >= array_length(global.browser_tabs))
    {
        show_debug_message("[TinyBox Tabs] ERRO: Índice inválido " + string(index));
        return false;
    }
    
    show_debug_message("[TinyBox Tabs] Alternando para aba " + string(index));
    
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

// Fechar aba
function tinybox_tabs_close(index)
{
    if (index < 0 || index >= array_length(global.browser_tabs))
    {
        return false;
    }
    
    var tab_count = array_length(global.browser_tabs);
    
    // Se é a última aba, ir para about:blank ao invés de fechar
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
            tab.url = "about:blank";
            tab.title = "Nova Aba";
        }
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
    
    // Remover do array
    array_delete(global.browser_tabs, index, 1);
    
    // Ajustar aba ativa
    if (global.browser_active_index == index)
    {
        // Fechou a aba ativa, ativar a anterior ou próxima
        var new_index = max(0, index - 1);
        tinybox_tabs_switch(new_index);
    }
    else if (global.browser_active_index > index)
    {
        // Ajustar índice se fechou aba antes da ativa
        global.browser_active_index--;
    }
    
    show_debug_message("[TinyBox Tabs] Aba fechada. Restantes: " + string(array_length(global.browser_tabs)));
    return true;
}

// Obter aba ativa
function tinybox_tabs_get_active()
{
    if (global.browser_active_index >= 0 && global.browser_active_index < array_length(global.browser_tabs))
    {
        return global.browser_tabs[global.browser_active_index];
    }
    return undefined;
}

// Contar abas
function tinybox_tabs_count()
{
    return array_length(global.browser_tabs);
}

// Atualizar URL/Título da aba (chamar quando CEF notificar mudança)
function tinybox_tabs_update_info(browser_instance)
{
    // Verificar se URL mudou
    if (tinycef_url_changed())
    {
        var new_url = tinycef_get_url();
        
        for (var i = 0; i < array_length(global.browser_tabs); i++)
        {
            var tab = global.browser_tabs[i];
            if (tab.instance == browser_instance)
            {
                tab.url = new_url;
                show_debug_message("[TinyBox Tabs] URL atualizada na aba " + string(i) + ": " + new_url);
                break;
            }
        }
    }
    
    // Verificar se título mudou
    if (tinycef_title_changed())
    {
        var new_title = tinycef_get_title();
        
        for (var i = 0; i < array_length(global.browser_tabs); i++)
        {
            var tab = global.browser_tabs[i];
            if (tab.instance == browser_instance)
            {
                tab.title = new_title;
                show_debug_message("[TinyBox Tabs] Título atualizado na aba " + string(i) + ": " + new_title);
                break;
            }
        }
    }
}

// Limpar tudo (Game End)
function tinybox_tabs_cleanup()
{
    show_debug_message("[TinyBox Tabs] Limpando sistema...");
    
    for (var i = array_length(global.browser_tabs) - 1; i >= 0; i--)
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
    
    global.browser_tabs = [];
    global.browser_active_index = -1;
    
    show_debug_message("[TinyBox Tabs] Cleanup completo");
}
