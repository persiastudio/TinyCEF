if (cef_initialized && cef_browser_id >= 0)
{
    tinycef_load_url(cef_browser_id, TCEFHpg);
    show_debug_message("[TinyCEF] ALARM 0 - URL chamada no slot " + string(cef_browser_id) + "!");
}
else
{
    show_debug_message("[TinyCEF] ALARM 0 - ERRO: CEF nao esta inicializado!");
}