var surw = BsWidth - 2;
image_xscale = surw / sprite_get_width(sprite_index);
TCEFSpY = BsmtTop + sprite_height + 1;
TCEFHgt = BHeight - sprite_height;
sel = 0;

//Inicializar o CEF
tinycef_set_locale(LangCEF);
tinycef_init(BsWidth, TCEFHgt);
tinycef_tabs_init();

event_user(0);

// Criar primeira aba através do sistema
var first_tab_index = tinycef_tabs_new("https://google.com.br", BsWidth, TCEFHgt, BmLayer[l], l);

if (first_tab_index >= 0)
{
    // Carregar URL após um pequeno delay
    var tab = global.browser_tabs[first_tab_index];
    if (instance_exists(tab.instance))
    {
        with (tab.instance)
        {
            alarm[0] = Frmrate/2; // Carregar primeira URL
        }
    }
}
else
{
    show_debug_message("[UI CREATE] ERRO ao criar primeira aba");
}

// ═════════════════════════════════════════════════════════════
// Criar elementos da UI
// ═════════════════════════════════════════════════════════════

instance_create_layer(x + 04, y + 32, BmLayer[l + 1], obj_tinycef_tab, {tab_number:0, mylayer:l + 1});
instance_create_layer(x + 04, y + 04, BmLayer[l + 1], obj_tinycef_left_arrow, {mylayer:l + 1});
instance_create_layer(x + 32, y + 04, BmLayer[l + 1], obj_tinycef_homepage, {mylayer:l + 1});
instance_create_layer(x + 60, y + 04, BmLayer[l + 1], obj_tinycef_right_arrow, {mylayer:l + 1});

var W = sprite_width;

// Bookmarks (826 → 56 px da direita)
instance_create_layer(
    x + (W - 56),
    y + 4,
    BmLayer[l + 1],
    obj_tinycef_bookmarks,
    { mylayer: l + 1 }
);

// Reload (854 → 28 px da direita)
instance_create_layer(
    x + (W - 28),
    y + 4,
    BmLayer[l + 1],
    obj_tinycef_reload,
    { mylayer: l + 1 }
);

// New tab (854 → 28 px da direita)
instance_create_layer(
    x + (W - 28),
    y + 32,
    BmLayer[l + 1],
    obj_tinycef_new_tab,
    { mylayer: l + 1 }
);