// tinycef_client.cpp
#include "tinycef_client.h"
#include "tinycef_bridge.h"
#include "include/cef_urlrequest.h"
#include "include/wrapper/cef_helpers.h"
#include <string>

// Variáveis globais para URL, título e favicon
extern std::string g_current_url;
extern std::string g_current_title;
extern bool g_url_changed;
extern bool g_title_changed;

static std::vector<uint8_t> g_favicon_data;
static int g_favicon_width = 0;
static int g_favicon_height = 0;
static bool g_favicon_changed = false;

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

// Helper class para download do favicon
class FaviconDownloader : public CefURLRequestClient
{
public:
    FaviconDownloader() : m_complete(false) {}

    // CefURLRequestClient - métodos obrigatórios
    void OnRequestComplete(CefRefPtr<CefURLRequest> request) override
    {
        m_complete = true;

        if (request->GetRequestStatus() == UR_SUCCESS && request->GetResponse()->GetStatus() == 200)
        {
            DebugLogFormat("[TinyCEF] Favicon baixado com sucesso - %zu bytes", m_data.size());
            ProcessFaviconData();
        }
        else
        {
            DebugLogFormat("[TinyCEF] Falha ao baixar favicon - Status: %d", request->GetRequestStatus());
        }
    }

    void OnDownloadData(CefRefPtr<CefURLRequest> request, const void* data, size_t data_length) override
    {
        const uint8_t* bytes = static_cast<const uint8_t*>(data);
        m_data.insert(m_data.end(), bytes, bytes + data_length);
    }

    void OnDownloadProgress(CefRefPtr<CefURLRequest> request, int64_t current, int64_t total) override
    {
        // Não precisa fazer nada aqui
    }

    void OnUploadProgress(CefRefPtr<CefURLRequest> request, int64_t current, int64_t total) override
    {
        // Não precisa fazer nada aqui
    }

    bool GetAuthCredentials(bool isProxy,
        const CefString& host,
        int port,
        const CefString& realm,
        const CefString& scheme,
        CefRefPtr<CefAuthCallback> callback) override
    {
        return false; // Sem autenticação
    }

private:
    void ProcessFaviconData()
    {
        // Verificar se é PNG válido (começa com signature PNG)
        if (m_data.size() < 8 ||
            m_data[0] != 0x89 || m_data[1] != 0x50 || m_data[2] != 0x4E || m_data[3] != 0x47)
        {
            DebugLog("[TinyCEF] Formato de favicon não suportado (apenas PNG)");
            return;
        }

        // Ler dimensões do PNG (bytes 16-23 do header IHDR)
        if (m_data.size() < 24)
        {
            DebugLog("[TinyCEF] PNG inválido - muito pequeno");
            return;
        }

        int width = (m_data[16] << 24) | (m_data[17] << 16) | (m_data[18] << 8) | m_data[19];
        int height = (m_data[20] << 24) | (m_data[21] << 16) | (m_data[22] << 8) | m_data[23];

        DebugLogFormat("[TinyCEF] Favicon PNG detectado - %dx%d", width, height);

        // Armazenar dados brutos do PNG (GameMaker vai decodificar)
        g_favicon_data = m_data;
        g_favicon_width = width;
        g_favicon_height = height;
        g_favicon_changed = true;
    }

    std::vector<uint8_t> m_data;
    bool m_complete;

    IMPLEMENT_REFCOUNTING(FaviconDownloader);
};

TinyCEFClient::TinyCEFClient(int width, int height)
    : m_width(width)
    , m_height(height)
    , m_browser(nullptr)
    , m_favicon_width(0)
    , m_favicon_height(0)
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

    if (browser && frame)
    {
        DebugLog("[TinyCEF] TinyCEFClient::OnBeforePopup - Redirecionando para mesma aba");
        frame->LoadURL(target_url);
    }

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

    const uint8_t* src = static_cast<const uint8_t*>(buffer);
    size_t pixelCount = width * height;
    std::vector<uint8_t> rgba(pixelCount * 4);

    for (size_t i = 0; i < pixelCount; i++)
    {
        size_t srcIdx = i * 4;
        size_t dstIdx = i * 4;

        rgba[dstIdx + 0] = src[srcIdx + 2]; // R = B
        rgba[dstIdx + 1] = src[srcIdx + 1]; // G = G
        rgba[dstIdx + 2] = src[srcIdx + 0]; // B = R
        rgba[dstIdx + 3] = src[srcIdx + 3]; // A = A
    }

    TinyCEFBridge_SetFrame(rgba.data(), width, height);
}

void TinyCEFClient::OnAcceleratedPaint(CefRefPtr<CefBrowser> browser,
    PaintElementType type,
    const RectList& dirtyRects,
    const CefAcceleratedPaintInfo& info)
{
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

void TinyCEFClient::OnFaviconURLChange(CefRefPtr<CefBrowser> browser,
    const std::vector<CefString>& icon_urls)
{
    if (icon_urls.empty())
    {
        DebugLog("[TinyCEF] TinyCEFClient::OnFaviconURLChange - Nenhum favicon disponível");
        return;
    }

    std::string favicon_url = icon_urls[0].ToString();
    DebugLogFormat("[TinyCEF] TinyCEFClient::OnFaviconURLChange - URL: %s", favicon_url.c_str());

    if (favicon_url == m_favicon_url)
    {
        DebugLog("[TinyCEF] TinyCEFClient::OnFaviconURLChange - Mesmo favicon, ignorando");
        return;
    }

    m_favicon_url = favicon_url;
    DownloadFavicon(favicon_url);
}

void TinyCEFClient::DownloadFavicon(const std::string& url)
{
    DebugLogFormat("[TinyCEF] TinyCEFClient::DownloadFavicon - Baixando: %s", url.c_str());

    CefRefPtr<CefRequest> request = CefRequest::Create();
    request->SetURL(url);
    request->SetMethod("GET");

    CefRefPtr<FaviconDownloader> downloader = new FaviconDownloader();
    CefURLRequest::Create(request, downloader.get(), nullptr);
}