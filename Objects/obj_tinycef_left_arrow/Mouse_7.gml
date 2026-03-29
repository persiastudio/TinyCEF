if (krnl_check_blocking() || !krnl_box_get_active(krnl_guess_box(mylayer))){exit;}

/// Botão Voltar
if (tinycef_can_go_back())
{
    tinycef_go_back();
}