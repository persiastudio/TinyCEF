image_index = ThmGrID mod 3;

if (krnl_check_blocking() || !krnl_box_get_active(krnl_guess_box(l))){exit;}

tb_textfield_process(tf);  // atualiza lógica do campo de texto

if (!tf.has_focus) && global.browser_active_index != -1
{
	tf.text = global.browser_tabs[global.browser_active_index].url;
}