// Alarm_0.gml - obj_tinycef_core
if (cef_skip_homepage)
{
    show_debug_message("[TinyCEF] ALARM 0 - Pulando homepage (URL-mode)");
    exit;
}

if (cef_initialized && cef_browser_id >= 0)
{
    tinycef_load_url(cef_browser_id, TCEFHpg);
    show_debug_message("[TinyCEF] ALARM 0 - URL chamada no slot " + string(cef_browser_id) + "!");
}
else
{
    show_debug_message("[TinyCEF] ALARM 0 - ERRO: CEF nao esta inicializado!");
}