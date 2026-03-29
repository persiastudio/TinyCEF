if (cef_initialized)
{
    tinycef_load_url(TCEFHpg);
    show_debug_message("[TinyCEF] ALARM 0 - URL chamada!");
}
else
{
    show_debug_message("[TinyCEF] ALARM 0 - ERRO: CEF não está inicializado!");
}