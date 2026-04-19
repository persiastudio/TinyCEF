/// Botao Voltar
if (krnl_check_blocking() || !krnl_box_get_active(krnl_guess_box(mylayer))){exit;}
if (ShLatch)
{
    var active = tinycef_tabs_get_active();
    if (active != undefined && active >= 0)
    {
        var bid = global.browser_tabs[active].instance.cef_browser_id;
        if (bid >= 0 && tinycef_can_go_back(bid))
        {
            tinycef_go_back(bid);
        }
    }
}