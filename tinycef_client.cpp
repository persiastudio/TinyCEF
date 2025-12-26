// tinycef_client.cpp
#include "tinycef_client.h"
#include "tinycef_bridge.h"
#include "include/cef_urlrequest.h"
#include "include/cef_task.h"
#include "include/cef_image.h"
#include "include/cef_values.h"
#include "include/wrapper/cef_helpers.h"
#include <string>
#include <atomic>
#include <mutex>
#include <cstdint>

// Variáveis globais para URL, título e favicon
extern std::string g_current_url;
extern std::string g_current_title;
extern bool g_url_changed;
extern bool g_title_changed;
extern std::mutex g_state_mutex;
extern std::vector<uint8_t> g_favicon_data;
extern std::vector<uint8_t> g_favicon_rgba_data;
extern int g_favicon_width;
extern int g_favicon_height;
extern bool g_favicon_changed;
extern std::atomic<bool> g_can_go_back;
extern std::atomic<bool> g_can_go_forward;
extern CefRefPtr<CefBrowser> g_browser;
extern std::atomic<bool> g_browser_created;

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

// Helper task to decode PNG -> RGBA on the CEF UI thread
class FaviconDecodeTask : public CefTask
{
public:
    explicit FaviconDecodeTask(std::vector<uint8_t> png_data)
        : png_data_(std::move(png_data))
    {
    }

    void Execute() override
    {
        if (png_data_.empty())
            return;

        CefRefPtr<CefImage> image = CefImage::CreateImage();
        if (!image->AddPNG(1.0f, png_data_.data(), png_data_.size()))
        {
            DebugLog("[TinyCEF] FaviconDecodeTask - Falha ao decodificar PNG");
            return;
        }

        int width = 0;
        int height = 0;
        CefRefPtr<CefBinaryValue> bitmap_data = image->GetAsBitmap(1.0f, CEF_COLOR_TYPE_RGBA_8888, CEF_ALPHA_TYPE_PREMULTIPLIED, width, height);
        if (!bitmap_data)
        {
            DebugLog("[TinyCEF] FaviconDecodeTask - Falha ao converter para RGBA");
            return;
        }

        const size_t expected_size = static_cast<size_t>(width) * height * 4;
        const size_t data_size = bitmap_data->GetSize();
        if (data_size != expected_size)
        {
            DebugLog("[TinyCEF] FaviconDecodeTask - Tamanho RGBA inesperado");
            return;
        }

        std::vector<unsigned char> rgba(expected_size);
        bitmap_data->GetData(rgba.data(), expected_size, 0);

        for (size_t i = 0; i + 3 < expected_size; i += 4)
        {
            const uint8_t a = rgba[i + 3];
            if (a == 0)
            {
                rgba[i] = rgba[i + 1] = rgba[i + 2] = 0;
                continue;
            }

            rgba[i] = static_cast<uint8_t>((static_cast<uint32_t>(rgba[i]) * 255 + a / 2) / a);
            rgba[i + 1] = static_cast<uint8_t>((static_cast<uint32_t>(rgba[i + 1]) * 255 + a / 2) / a);
            rgba[i + 2] = static_cast<uint8_t>((static_cast<uint32_t>(rgba[i + 2]) * 255 + a / 2) / a);
        }

        std::lock_guard<std::mutex> lock(g_state_mutex);
        g_favicon_data = std::move(png_data_);
        g_favicon_width = width;
        g_favicon_height = height;
        g_favicon_rgba_data = std::move(rgba);
        g_favicon_changed = true;
    }

private:
    std::vector<uint8_t> png_data_;

    IMPLEMENT_REFCOUNTING(FaviconDecodeTask);
};

// CORREÇÃO: Helper class com gerenciamento adequado de memória e despacho para UI
class FaviconDownloader : public CefURLRequestClient
{
public:
    FaviconDownloader() : m_complete(false) {}

    // CORREÇÃO: Destruidor que libera memória
    ~FaviconDownloader()
    {
        m_data.clear();
        m_data.shrink_to_fit();
    }

    void OnRequestComplete(CefRefPtr<CefURLRequest> request) override
    {
        m_complete = true;

        if (request->GetRequestStatus() == UR_SUCCESS && request->GetResponse()->GetStatus() == 200)
        {
            DebugLogFormat("[TinyCEF] Favicon baixado com sucesso - %zu bytes", m_data.size());
            CefPostTask(TID_UI, new FaviconDecodeTask(std::move(m_data)));
        }
        else
        {
            DebugLogFormat("[TinyCEF] Falha ao baixar favicon - Status: %d", request->GetRequestStatus());
        }

        // CORREÇÃO: Limpar dados após processar
        m_data.clear();
        m_data.shrink_to_fit();
    }

    void OnDownloadData(CefRefPtr<CefURLRequest> request, const void* data, size_t data_length) override
    {
        const uint8_t* bytes = static_cast<const uint8_t*>(data);

        // CORREÇÃO: Limitar tamanho máximo do favicon para evitar leak de memória
        const size_t MAX_FAVICON_SIZE = 512 * 1024; // 512KB

        if (m_data.size() + data_length > MAX_FAVICON_SIZE)
        {
            DebugLog("[TinyCEF] Favicon muito grande, ignorando");
            return;
        }

        m_data.insert(m_data.end(), bytes, bytes + data_length);
    }

    void OnDownloadProgress(CefRefPtr<CefURLRequest> request, int64_t current, int64_t total) override {}
    void OnUploadProgress(CefRefPtr<CefURLRequest> request, int64_t current, int64_t total) override {}

    bool GetAuthCredentials(bool isProxy,
        const CefString& host,
        int port,
        const CefString& realm,
        const CefString& scheme,
        CefRefPtr<CefAuthCallback> callback) override
    {
        return false;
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

// CORREÇÃO: Destruidor que garante limpeza
TinyCEFClient::~TinyCEFClient()
{
    DebugLog("[TinyCEF] TinyCEFClient::Destructor");

    m_favicon_data.clear();
    m_favicon_data.shrink_to_fit();

    m_browser = nullptr;
}

void TinyCEFClient::OnAfterCreated(CefRefPtr<CefBrowser> browser)
{
    DebugLog("[TinyCEF] TinyCEFClient::OnAfterCreated");

    if (!m_browser)
    {
        m_browser = browser;
        DebugLog("[TinyCEF] TinyCEFClient::OnAfterCreated - Browser armazenado");
    }

    g_browser = browser;
    g_browser_created = (browser != nullptr);
    if (browser)
    {
        g_can_go_back = browser->CanGoBack();
        g_can_go_forward = browser->CanGoForward();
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

    // CORREÇÃO: Limpar recursos ao fechar
    m_favicon_data.clear();
    m_favicon_data.shrink_to_fit();
    m_favicon_url.clear();

    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        g_favicon_data.clear();
        g_favicon_data.shrink_to_fit();
        g_favicon_rgba_data.clear();
        g_favicon_rgba_data.shrink_to_fit();
        g_favicon_width = 0;
        g_favicon_height = 0;
        g_favicon_changed = false;
    }

    m_browser = nullptr;
    g_browser = nullptr;
    g_browser_created = false;
    g_can_go_back = false;
    g_can_go_forward = false;
    m_favicon_downloader = nullptr;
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

    if (browser && frame)
    {
        DebugLog("[TinyCEF] TinyCEFClient::OnBeforePopup - Redirecionando para mesma aba");
        frame->LoadURL(target_url);
    }

    return true;
}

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
        return;
    }

    const uint8_t* src = static_cast<const uint8_t*>(buffer);
    size_t pixelCount = width * height;

    // CORREÇÃO: Usar buffer estático thread-local para evitar alocações
    thread_local std::vector<uint8_t> rgba;

    size_t required_size = pixelCount * 4;
    if (rgba.capacity() < required_size)
    {
        rgba.reserve(required_size);
    }
    rgba.resize(required_size);

    // Conversão BGRA → RGBA (otimizada)
    for (size_t i = 0; i < pixelCount; i++)
    {
        size_t idx = i * 4;

        rgba[idx + 0] = src[idx + 2]; // R = B
        rgba[idx + 1] = src[idx + 1]; // G = G
        rgba[idx + 2] = src[idx + 0]; // B = R
        rgba[idx + 3] = src[idx + 3]; // A = A
    }

    TinyCEFBridge_SetFrame(rgba.data(), width, height);
}

void TinyCEFClient::OnAcceleratedPaint(CefRefPtr<CefBrowser> browser,
    PaintElementType type,
    const RectList& dirtyRects,
    const CefAcceleratedPaintInfo& info)
{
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

void TinyCEFClient::OnLoadingStateChange(CefRefPtr<CefBrowser> browser, bool isLoading, bool canGoBack, bool canGoForward)
{
    (void)isLoading;
    g_can_go_back = canGoBack;
    g_can_go_forward = canGoForward;
}

void TinyCEFClient::OnAddressChange(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    const CefString& url)
{
    if (frame->IsMain())
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        g_current_url = url.ToString();
        g_url_changed = true;
        DebugLogFormat("[TinyCEF] TinyCEFClient::OnAddressChange - URL: %s", g_current_url.c_str());
    }
}

void TinyCEFClient::OnTitleChange(CefRefPtr<CefBrowser> browser,
    const CefString& title)
{
    std::lock_guard<std::mutex> lock(g_state_mutex);
    g_current_title = title.ToString();
    g_title_changed = true;
    DebugLogFormat("[TinyCEF] TinyCEFClient::OnTitleChange - Título: %s", g_current_title.c_str());
}

void TinyCEFClient::OnFaviconURLChange(CefRefPtr<CefBrowser> browser,
    const std::vector<CefString>& icon_urls)
{
    if (icon_urls.empty())
    {
        return;
    }

    std::string favicon_url = icon_urls[0].ToString();

    if (favicon_url == m_favicon_url)
    {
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

    m_favicon_downloader = new FaviconDownloader();
    CefURLRequest::Create(request, m_favicon_downloader, nullptr);
}