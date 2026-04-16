// Encontra o tab pelo id estável
var tab_data = undefined;
for (var i = 0; i < array_length(global.browser_tabs); i++)
{
    if (global.browser_tabs[i].id == tab_number) { tab_data = global.browser_tabs[i]; break; }
}
if (tab_data == undefined) { exit; }

krnl_render(id, 1, sel);
draw_set_font(fnt_carlito_11);
draw_set_color(ThmText);
var tab_w      = 162 * image_xscale;
var text_max_w = tab_w - 42;
draw_set_halign(fa_left);
draw_set_valign(fa_middle);
var title_fit = tb_text_ellipsis(tab_data.title, text_max_w);
draw_text(x + 24, y + 11, title_fit);