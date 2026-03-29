// Desenhar o favicon
if (global.browser_favicon_valid[context])
{
    if (surface_exists(global.browser_favicon_surface[context]))
    {
        draw_surface(global.browser_favicon_surface[context], x + 1, y + 1);
    }
}