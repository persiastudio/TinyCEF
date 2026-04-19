if (!cef_initialized)
{
    draw_text(BsmLeft + 16, BsmtTop + 64, "TinyCEF failed to start. Delete CEF file in TinyCEF Folder.");
    exit;
}

// 1. Criar surface se não existir
if (!surface_exists(cef_surface))
{
    show_debug_message("[GML] DRAW - Criando surface " + string(cef_width) + "x" + string(cef_height));
    cef_surface = surface_create(cef_width, cef_height);
    surface_set_target(cef_surface);
    draw_clear_alpha(c_black, 0);
    surface_reset_target();
}

if (cef_has_new_frame)
{
    cef_has_new_frame = false;
    
    if (buffer_exists(cef_buffer) && surface_exists(cef_surface))
    {
        buffer_seek(cef_buffer, buffer_seek_start, 0);
        buffer_set_surface(cef_buffer, cef_surface, 0);
    }
}

if (surface_exists(cef_surface))
{
    draw_surface(cef_surface, cef_x, cef_y);
}