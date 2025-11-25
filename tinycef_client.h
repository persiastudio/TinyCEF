#pragma once

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include "include/cef_client.h"
#include "include/cef_render_handler.h"
#include "include/cef_life_span_handler.h"


class TinyCEFClient :
    public CefClient,
    public CefRenderHandler,
    public CefLifeSpanHandler            // << ESSENCIAL
{
public:
    TinyCEFClient(int width, int height);

    // Browser getter para tinycef.cpp
    CefRefPtr<CefBrowser> GetBrowser() const { return m_browser; }

    // Handlers requeridos pelo CEF
    CefRefPtr<CefRenderHandler> GetRenderHandler() override { return this; }
    CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override { return this; }

    // ---------- CefLifeSpanHandler ----------
    void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;

    // ---------- CefRenderHandler ----------
    bool GetRootScreenRect(CefRefPtr<CefBrowser> browser, CefRect& rect) override;
    void GetViewRect(CefRefPtr<CefBrowser> browser, CefRect& rect) override;
    bool GetScreenPoint(CefRefPtr<CefBrowser> browser,
        int viewX, int viewY,
        int& screenX, int& screenY) override;
    bool GetScreenInfo(CefRefPtr<CefBrowser> browser,
        CefScreenInfo& screen_info) override;

    void OnPopupShow(CefRefPtr<CefBrowser> browser, bool show) override;
    void OnPopupSize(CefRefPtr<CefBrowser> browser, const CefRect& rect) override;

    void OnPaint(CefRefPtr<CefBrowser> browser,
        PaintElementType type,
        const RectList& dirtyRects,
        const void* buffer,
        int width,
        int height) override;

    void OnAcceleratedPaint(CefRefPtr<CefBrowser> browser,
        PaintElementType type,
        const RectList& dirtyRects,
        const CefAcceleratedPaintInfo& info) override;

    bool StartDragging(CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefDragData> drag_data,
        DragOperationsMask allowed_ops,
        int x,
        int y) override;

    void UpdateDragCursor(CefRefPtr<CefBrowser> browser,
        DragOperation operation) override;

private:
    int m_width;
    int m_height;

    CefRefPtr<CefBrowser> m_browser;     // Browser real da instância

    IMPLEMENT_REFCOUNTING(TinyCEFClient);
};
