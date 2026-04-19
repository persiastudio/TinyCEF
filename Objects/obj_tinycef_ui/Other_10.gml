/// @desc Cria o textfield
tf = tb_textfield_create
(
	x + 88, y + 4, 
	734 * BsWidth / sprite_width, 
	24 * image_yscale, fnt_carlito_14
);

tf.text = "about:blank";
tf.caret = string_length(tf.text);
tf.select_start = tf.caret;
tf.select_end   = tf.caret;

// Defina a fonte usada na barra
tf_font = fnt_carlito_14; // ou qualquer outra fonte
tf_color = c_black;