if (krnl_check_blocking() || !krnl_box_get_active(krnl_guess_box(mylayer))){exit;}
sel = 1;
ShClick = 1;
ShMsCol = 1;

// Alternar para esta aba ao clicar (usa ID, não índice)
tinycef_tabs_switch_by_id(tab_number);