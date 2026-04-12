//tinycef_set_ublock_id();

var active = tinycef_tabs_get_active();
if (active != undefined && active >= 0)
{
    var tab = global.browser_tabs[active];
    if (instance_exists(tab.instance) && tab.instance.cef_browser_id >= 0)
    {
        var ublock_url = tinycef_get_ublock_url();
		var ext_slot = tinycef_create_browser_url(BsWidth, TCEFHgt, ublock_url);
    }
}