krnl_ATCS(id, 1, sel);

draw_set_font(fnt_carlito_11);
draw_set_color(ThmText);
var tab_w = 162 * image_xscale;
var pad_l = 24;
var pad_r = 18;

var text_max_w = tab_w - (pad_l + pad_r);

// setar fonte e alinhamento (se você usa fonte específica)
draw_set_halign(fa_left);
draw_set_valign(fa_middle);

// texto truncado
var title_fit = tb_text_ellipsis(global.browser_tabs[tab_number].title, text_max_w);

// desenhar
draw_text(x + pad_l, y + 11, title_fit);