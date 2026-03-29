/// ============================================
/// DESTROY EVENT - obj_tinycef_core
/// ============================================
show_debug_message("[GML] Destroy TinyCEF browser");

if (cef_initialized)
{
    tinycef_close_browser();
    cef_initialized = false;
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