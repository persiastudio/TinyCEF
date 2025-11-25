#include "tinycef_client.h"
#include "tinycef_bridge.h"

TinyCEFClient::TinyCEFClient(int width, int height)
    : m_width(width), m_height(height)
{
}

void TinyCEFClient::OnAfterCreated(CefRefPtr<CefBrowser> browser)
{
    m_browser = browser;
}

bool TinyCEFClient::GetRootScreenRect(CefRefPtr<CefBrowser> browser, CefRect& rect)
{
    rect = CefRect(0, 0, m_width, m_height);
    return true;
}

void TinyCEFClient::GetViewRect(CefRefPtr<CefBrowser> browser, CefRect& rect)
{
    rect = CefRect(0, 0, m_width, m_height);
}

bool TinyCEFClient::GetScreenPoint(CefRefPtr<CefBrowser> browser,
    int viewX,
    int viewY,
    int& screenX,
    int& screenY)
{
    screenX = viewX;
    screenY = viewY;
    return true;
}

bool TinyCEFClient::GetScreenInfo(CefRefPtr<CefBrowser> browser,
    CefScreenInfo& screen_info)
{
    screen_info.device_scale_factor = 1.0;
    screen_info.depth = 32;
    screen_info.depth_per_component = 8;
    screen_info.is_monochrome = false;

    screen_info.rect = CefRect(0, 0, m_width, m_height);
    screen_info.available_rect = screen_info.rect;

    return true;
}

void TinyCEFClient::OnPopupShow(CefRefPtr<CefBrowser> browser, bool show)
{
}

void TinyCEFClient::OnPopupSize(CefRefPtr<CefBrowser> browser, const CefRect& rect)
{
}

void TinyCEFClient::OnPaint(CefRefPtr<CefBrowser> browser,
    PaintElementType type,
    const RectList& dirtyRects,
    const void* buffer,
    int width,
    int height)
{
    TinyCEFBridge_SetFrame(reinterpret_cast<const uint8_t*>(buffer), width, height);
}

void TinyCEFClient::OnAcceleratedPaint(CefRefPtr<CefBrowser> browser,
    PaintElementType type,
    const RectList& dirtyRects,
    const CefAcceleratedPaintInfo& info)
{
    // Não utilizado
}

bool TinyCEFClient::StartDragging(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefDragData> drag_data,
    DragOperationsMask allowed_ops,
    int x, int y)
{
    return false;
}

void TinyCEFClient::UpdateDragCursor(CefRefPtr<CefBrowser> browser,
    DragOperation operation)
{
}