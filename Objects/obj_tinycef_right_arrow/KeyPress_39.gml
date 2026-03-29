/// Botão Avançar
if (krnl_check_blocking() || !krnl_box_get_active(krnl_guess_box(mylayer))){exit;}
if (ShLatch)
{
	if (tinycef_can_go_forward())
	{
	    tinycef_go_forward();
	}
}