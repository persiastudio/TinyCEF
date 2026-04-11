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

var slot = tinycef_create_browser(cef_width, cef_height);

if (slot >= 0)
{
    cef_browser_id = slot;
    cef_initialized = true;
    tinycef_set_framerate(slot, Frmrate);
    show_debug_message("[TinyCEF] CREATE - Browser criado no slot " + string(slot) + " FPS: " + string(Frmrate));
}
else
{
    show_debug_message("[TinyCEF] CREATE - ERRO ao criar browser");
}