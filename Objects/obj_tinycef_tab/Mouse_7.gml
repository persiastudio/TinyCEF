if (krnl_check_blocking() || !krnl_box_get_active(krnl_guess_box(mylayer))){exit;}
sel = 1;
ShClick = 1;
ShMsCol = 1;

// Alternar para esta aba ao clicar
if (global.browser_active_index != tab_number)
{
    tinycef_tabs_switch(tab_number);
}