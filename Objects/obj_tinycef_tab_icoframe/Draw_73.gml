// Desenhar o favicon - encontrar o indice real da tab pelo ID
var idx = -1;
for (var i = 0; i < array_length(global.browser_tabs); i++)
{
    if (global.browser_tabs[i].id == context) { idx = i; break; }
}
if (idx >= 0 && idx < array_length(global.browser_favicon_valid))
{
    if (global.browser_favicon_valid[idx])
    {
        if (surface_exists(global.browser_favicon_surface[idx]))
        {
            draw_surface(global.browser_favicon_surface[idx], x + 1, y + 1);
        }
    }
}