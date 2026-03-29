if (!cef_initialized){exit;}

if (tinycef_frame_ready() == 1)
{
    var buffer_addr = buffer_get_address(cef_buffer);
    tinycef_set_target_buffer(buffer_addr);

    if (tinycef_copy_frame(cef_buffer_size))
    {
        cef_has_new_frame = true;
    }
}

if (krnl_check_blocking() || !krnl_box_get_active(krnl_guess_box(l))){exit;}

var prev_focus = cef_has_focus;
var mouse_over_cef = point_in_rectangle(
    mouse_x, mouse_y,
    cef_x, cef_y,
    cef_x + cef_width,
    cef_y + cef_height
);

if (!BxShelf && !ShIfOpn)
{
    cef_has_focus = mouse_over_cef;

    if (cef_has_focus != prev_focus)
    {
        if (cef_has_focus)
        {
            cef_kb_prev_len = string_length(keyboard_string);
            tinycef_set_focus(1);
        }
        else
        {
            tinycef_set_focus(0);
        }
    }

    if (mouse_over_cef)
    {
        var rel_x = mouse_x - cef_x;
        var rel_y = mouse_y - cef_y;

        tinycef_mouse_move(rel_x, rel_y);

        tinycef_process_mouse_button(mb_left,   rel_x, rel_y);
        tinycef_process_mouse_button(mb_right,  rel_x, rel_y);
        tinycef_process_mouse_button(mb_middle, rel_x, rel_y);

        if (mouse_wheel_up())   { tinycef_mouse_wheel(rel_x, rel_y,  120); }
        if (mouse_wheel_down()) { tinycef_mouse_wheel(rel_x, rel_y, -120); }
    }
    else
    {
        cef_mouse_prev = array_create(4, false);
    }

    if (cef_has_focus)
    {
        if (cef_ar_key != -1)
        {
            if (keyboard_check(cef_ar_key))
            {
                if (current_time >= cef_ar_timer)
                {
                    tinycef_key_down(cef_ar_key);
                    tinycef_key_up(cef_ar_key);
                    cef_ar_timer = current_time + cef_ar_rate;
                }
            }
            else
            {
                cef_ar_key = -1;
            }
        }

        for (var k = 1; k < 256; k++)
        {
            var now  = keyboard_check(k);
            var prev = cef_key_prev[k];

            if (now && !prev)
            {
                tinycef_key_down(k);
                if (array_contains(cef_special_keys, k))
                {
                    cef_ar_key   = k;
                    cef_ar_timer = current_time + 400;
                }
            }
            else if (!now && prev)
            {
                tinycef_key_up(k);
                if (cef_ar_key == k) { cef_ar_key = -1; }
            }

            cef_key_prev[k] = now;
        }

        var ks  = keyboard_string;
        var len = string_length(ks);

        if (len > cef_kb_prev_len)
        {
            for (var i = cef_kb_prev_len + 1; i <= len; i++)
            {
                var ch   = string_char_at(ks, i);
                var code = ord(ch);
                if (code > 0) { tinycef_char(code); }
            }
        }

        cef_kb_prev_len = len;
    }
    else
    {
        cef_kb_prev_len = string_length(keyboard_string);
    }
}

if (my_tab_index != -1)
{
    tinycef_tabs_update_info(id);
}