/// ============================================
/// DESTROY EVENT - obj_tinycef_core
/// ============================================
show_debug_message("[GML] Destroy TinyCEF browser slot: " + string(cef_browser_id));

if (cef_initialized && cef_browser_id >= 0)
{
    tinycef_close_browser(cef_browser_id);
    cef_initialized = false;
    cef_browser_id = -1;
}

if (buffer_exists(cef_buffer))
{
    buffer_delete(cef_buffer);
    cef_buffer = -1;
}

if (surface_exists(cef_surface))
{
    surface_free(cef_surface);
    cef_surface = -1;
}