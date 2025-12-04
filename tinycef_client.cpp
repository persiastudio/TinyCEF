// tinycef_client.cpp
#include "tinycef_client.h"
#include "tinycef_bridge.h"
#include <string>

// Variável global para armazenar URL e título atuais
static std::string g_current_url = "";
static std::string g_current_title = "";
static bool g_url_changed = false;
static bool g_title_changed = false;

static void DebugLog(const char* message)
{
    OutputDebugStringA(message);
    OutputDebugStringA("\n");
}

static void DebugLogFormat(const char* format, ...)
{
    char buffer[512];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    DebugLog(buffer);
}

TinyCEFClient::TinyCEFClient(int width, int height)
    : m_width(width)
    , m_height(height)
    , m_browser(nullptr)
{
    DebugLogFormat("[TinyCEF] TinyCEFClient::Constructor - %dx%d", width, height);
}

// ========== CefLifeSpanHandler ==========

void TinyCEFClient::OnAfterCreated(CefRefPtr<CefBrowser> browser)
{
    DebugLog("[TinyCEF] TinyCEFClient::OnAfterCreated");

    if (!m_browser)
    {
        m_browser = browser;
        DebugLog("[TinyCEF] TinyCEFClient::OnAfterCreated - Browser armazenado");
    }
}

bool TinyCEFClient::DoClose(CefRefPtr<CefBrowser> browser)
{
    DebugLog("[TinyCEF] TinyCEFClient::DoClose");
    return false;
}

void TinyCEFClient::OnBeforeClose(CefRefPtr<CefBrowser> browser)
{
    DebugLog("[TinyCEF] TinyCEFClient::OnBeforeClose");
    m_browser = nullptr;
}

bool TinyCEFClient::OnBeforePopup(
    CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    int popup_id,
    const CefString& target_url,
    const CefString& target_frame_name,
    CefLifeSpanHandler::WindowOpenDisposition target_disposition,
    bool user_gesture,
    const CefPopupFeatures& popupFeatures,
    CefWindowInfo& windowInfo,
    CefRefPtr<CefClient>& client,
    CefBrowserSettings& settings,
    CefRefPtr<CefDictionaryValue>& extra_info,
    bool* no_javascript_access)
{
    std::string url = target_url.ToString();
    DebugLogFormat("[TinyCEF] TinyCEFClient::OnBeforePopup - URL: %s", url.c_str());
    DebugLogFormat("[TinyCEF] TinyCEFClient::OnBeforePopup - Disposition: %d", target_disposition);

    // WOD_NEW_FOREGROUND_TAB = Nova aba em primeiro plano
    // WOD_NEW_BACKGROUND_TAB = Nova aba em segundo plano
    // WOD_NEW_POPUP = Pop-up
    // WOD_NEW_WINDOW = Nova janela

    // COMPORTAMENTO PADRÃO: Redirecionar para mesma aba
    if (browser && frame)
    {
        DebugLog("[TinyCEF] TinyCEFClient::OnBeforePopup - Redirecionando para mesma aba");
        frame->LoadURL(target_url);
    }

    // Bloqueia a criação de nova janela
    return true;
}

// ========== CefRenderHandler ==========

bool TinyCEFClient::GetRootScreenRect(CefRefPtr<CefBrowser> browser, CefRect& rect)
{
    rect.x = 0;
    rect.y = 0;
    rect.width = m_width;
    rect.height = m_height;
    return true;
}

void TinyCEFClient::GetViewRect(CefRefPtr<CefBrowser> browser, CefRect& rect)
{
    rect.x = 0;
    rect.y = 0;
    rect.width = m_width;
    rect.height = m_height;
}

bool TinyCEFClient::GetScreenPoint(CefRefPtr<CefBrowser> browser,
    int viewX, int viewY,
    int& screenX, int& screenY)
{
    screenX = viewX;
    screenY = viewY;
    return true;
}

bool TinyCEFClient::GetScreenInfo(CefRefPtr<CefBrowser> browser,
    CefScreenInfo& screen_info)
{
    screen_info.device_scale_factor = 1.0f;
    screen_info.rect.x = 0;
    screen_info.rect.y = 0;
    screen_info.rect.width = m_width;
    screen_info.rect.height = m_height;
    screen_info.available_rect = screen_info.rect;
    return true;
}

void TinyCEFClient::OnPopupShow(CefRefPtr<CefBrowser> browser, bool show)
{
    DebugLogFormat("[TinyCEF] TinyCEFClient::OnPopupShow - %s", show ? "true" : "false");
}

void TinyCEFClient::OnPopupSize(CefRefPtr<CefBrowser> browser, const CefRect& rect)
{
    DebugLogFormat("[TinyCEF] TinyCEFClient::OnPopupSize - %dx%d", rect.width, rect.height);
}

void TinyCEFClient::OnPaint(CefRefPtr<CefBrowser> browser,
    PaintElementType type,
    const RectList& dirtyRects,
    const void* buffer,
    int width,
    int height)
{
    if (type != PET_VIEW)
        return;

    if (!buffer || width <= 0 || height <= 0)
    {
        DebugLog("[TinyCEF] TinyCEFClient::OnPaint - Buffer inválido");
        return;
    }

    // Converter BGRA para RGBA
    const uint8_t* src = static_cast<const uint8_t*>(buffer);
    size_t pixelCount = width * height;
    std::vector<uint8_t> rgba(pixelCount * 4);

    for (size_t i = 0; i < pixelCount; i++)
    {
        size_t srcIdx = i * 4;
        size_t dstIdx = i * 4;

        // BGRA -> RGBA
        rgba[dstIdx + 0] = src[srcIdx + 2]; // R = B
        rgba[dstIdx + 1] = src[srcIdx + 1]; // G = G
        rgba[dstIdx + 2] = src[srcIdx + 0]; // B = R
        rgba[dstIdx + 3] = src[srcIdx + 3]; // A = A
    }

    // Enviar frame convertido para o bridge
    TinyCEFBridge_SetFrame(rgba.data(), width, height);
}

void TinyCEFClient::OnAcceleratedPaint(CefRefPtr<CefBrowser> browser,
    PaintElementType type,
    const RectList& dirtyRects,
    const CefAcceleratedPaintInfo& info)
{
    // Não usado em modo software
    DebugLog("[TinyCEF] TinyCEFClient::OnAcceleratedPaint - Ignorado");
}

bool TinyCEFClient::StartDragging(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefDragData> drag_data,
    DragOperationsMask allowed_ops,
    int x,
    int y)
{
    return false;
}

void TinyCEFClient::UpdateDragCursor(CefRefPtr<CefBrowser> browser,
    DragOperation operation)
{
    // Não implementado
}

// ========== CefLoadHandler ==========

void TinyCEFClient::OnLoadEnd(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    int httpStatusCode)
{
    if (frame->IsMain())
    {
        DebugLogFormat("[TinyCEF] TinyCEFClient::OnLoadEnd - Status: %d", httpStatusCode);
    }
}

void TinyCEFClient::OnLoadError(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    ErrorCode errorCode,
    const CefString& errorText,
    const CefString& failedUrl)
{
    if (frame->IsMain())
    {
        std::string url = failedUrl.ToString();
        std::string error = errorText.ToString();
        DebugLogFormat("[TinyCEF] TinyCEFClient::OnLoadError - URL: %s, Erro: %s", url.c_str(), error.c_str());
    }
}

// ========== CefDisplayHandler ==========

void TinyCEFClient::OnAddressChange(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    const CefString& url)
{
    if (frame->IsMain())
    {
        g_current_url = url.ToString();
        g_url_changed = true;
        DebugLogFormat("[TinyCEF] TinyCEFClient::OnAddressChange - URL: %s", g_current_url.c_str());
    }
}

void TinyCEFClient::OnTitleChange(CefRefPtr<CefBrowser> browser,
    const CefString& title)
{
    g_current_title = title.ToString();
    g_title_changed = true;
    DebugLogFormat("[TinyCEF] TinyCEFClient::OnTitleChange - Título: %s", g_current_title.c_str());
}