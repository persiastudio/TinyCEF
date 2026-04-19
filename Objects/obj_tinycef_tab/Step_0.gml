if (krnl_check_blocking() || !krnl_box_get_active(krnl_guess_box(mylayer))){exit;}

// Verifica se a aba com este id ainda existe
var exists = false;
for (var i = 0; i < array_length(global.browser_tabs); i++)
{
    if (global.browser_tabs[i].id == tab_number) { exists = true; break; }
}
if (!exists) { instance_destroy(); exit; }

var active_tab = global.browser_tabs[global.browser_active_index];
var is_active  = (active_tab.id == tab_number);
a = is_active;
image_index  = (ThmGrID mod 3) * 2 + !a;
image_xscale = obj_tinycef_ui.image_xscale;