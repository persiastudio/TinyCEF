if (tf.has_focus)
{
    var active = tinycef_tabs_get_active();
    if (active != undefined && active >= 0)
    {
        var tab = global.browser_tabs[active];
        if (instance_exists(tab.instance) && tab.instance.cef_browser_id >= 0)
        {
            tinycef_load_url(tab.instance.cef_browser_id, tf.text);
        }
    }
    tf.has_focus = 0;
}