a = 0;
sel = 0;
image_speed = 0;

// Comparar pelo ID estável da tab, não pelo índice
var active = tinycef_tabs_get_active();
var is_active = false;
if (active != undefined && active >= 0)
{
    is_active = (global.browser_tabs[active].id == tab_number);
}
if (is_active)
{
        image_index = 0;
}
else
{
        image_index = 1;
}

image_xscale = obj_tinycef_ui.image_xscale;

var W = sprite_width;
favicon = instance_create_layer
                (
                        x + 3, y + 3, BmLayer[mylayer + 1],
                        obj_tinycef_tab_icoframe,
                        {
                                context: tab_number, mylayer:mylayer + 1
                        }
                );
myclose = instance_create_layer(x + (W - 15), y + 7, BmLayer[mylayer + 1], obj_tinycef_closetab,{context: tab_number, mylayer:mylayer + 1});