// Create_0.gml - obj_tinycef_core
show_debug_message("[TinyCEF] CREATE - TinyCEF Browser iniciando...");
cef_width  = BsWidth;
cef_height = TCEFHgt;
cef_surface = -1;
cef_browser_id = -1;
cef_buffer = buffer_create(cef_width * cef_height * 4, buffer_fixed, 1);
cef_buffer_size = buffer_get_size(cef_buffer);
cef_has_new_frame = false;
cef_x = x;
cef_y = y;
cef_url = "about:blank";
cef_mouse_prev = array_create(4, false);
cef_key_prev = array_create(256, 0);
cef_ar_key   = -1;
cef_ar_timer = 0;
cef_ar_rate  = 35;
cef_kb_prev_len = string_length(keyboard_string);
cef_has_focus   = true;
cef_special_keys = [
    vk_backspace, vk_delete, vk_alt,
    vk_left, vk_right, vk_up, vk_down,
    vk_home, vk_end, vk_enter, vk_tab, vk_shift
];
cef_initialized = false;
my_tab_index = -1;
cef_skip_homepage = false;  // NOVO: pular Alarm 0 homepage

// Receber parametros passados via instance_create_layer struct
// GameMaker injeta variaveis do struct ANTES do Create Event rodar
if (variable_instance_exists(id, "_cef_start_url"))
{
    cef_url = _cef_start_url;
    cef_skip_homepage = true;  // nao carregar homepage depois
}

var slot = -1;

if (cef_skip_homepage && cef_url != "about:blank" && cef_url != "")
{
    // Modo URL: cria o browser JA com a URL inicial
    slot = tinycef_create_browser_url(cef_width, cef_height, cef_url);
    show_debug_message("[TinyCEF] CREATE - Browser criado em URL-mode no slot " + string(slot));
}
else
{
    // Modo padrao: cria browser vazio e navega depois
    slot = tinycef_create_browser(cef_width, cef_height);
    show_debug_message("[TinyCEF] CREATE - Browser criado em modo padrao no slot " + string(slot));
}

if (slot >= 0)
{
    cef_browser_id = slot;
    cef_initialized = true;
    tinycef_set_framerate(slot, Frmrate);
    show_debug_message("[TinyCEF] CREATE - Browser inicializado no slot " + string(slot) + " FPS: " + string(Frmrate));
}
else
{
    show_debug_message("[TinyCEF] CREATE - ERRO ao criar browser");
}