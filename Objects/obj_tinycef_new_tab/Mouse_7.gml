if (krnl_check_blocking() || !krnl_box_get_active(krnl_guess_box(mylayer))){exit;}
if tinycef_tabs_count() >= 5 { exit; }

var ui      = obj_tinycef_ui;
var tab_w   = floor(162 * ui.image_xscale);
var tab_idx = tinycef_tabs_count();
var tab_x   = ui.x + 4 + (tab_idx * tab_w);
var tab_y   = ui.y + 32;

var new_tab_id = tinycef_tabs_new_url("about:blank", BsWidth, TCEFHgt, BmLayer[mylayer], mylayer);

if new_tab_id >= 0
{
    instance_create_layer(tab_x, tab_y, BmLayer[mylayer], obj_tinycef_tab, {tab_number: (tinycef_tabs_count() - 1), mylayer: mylayer});
    tinycef_tabs_switch_by_id(new_tab_id);
}