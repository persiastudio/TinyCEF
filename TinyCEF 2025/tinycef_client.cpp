// tinycef_client.cpp - V2.0 MULTI-BROWSER (per-slot routing)
#include "tinycef_client.h"
#include "tinycef_slots.h"
#include "tinycef_bridge.h"
#include "tinycef_app.h"
#include "include/cef_urlrequest.h"
#include "include/cef_task.h"
#include "include/cef_image.h"
#include "include/cef_response.h"
#include "include/wrapper/cef_helpers.h"
#include <string>
#include <atomic>
#include <mutex>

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

// ============================================================
// Favicon Decode Task (usa slot_id para armazenar no slot correto)
// ============================================================
class FaviconDecodeTask : public CefTask
{
public:
	explicit FaviconDecodeTask(std::vector<uint8_t> png_data, int slot_id)
		: png_data_(std::move(png_data)), slot_id_(slot_id)
	{
	}

	void Execute() override
	{
		if (png_data_.empty()) return;
		if (slot_id_ < 0 || slot_id_ >= TINYCEF_MAX_BROWSERS) return;
		if (!g_slots[slot_id_].active) return;

		CefRefPtr<CefImage> image = CefImage::CreateImage();
		if (!image->AddPNG(1.0f, png_data_.data(), png_data_.size()))
		{
			DebugLog("[TinyCEF] FaviconDecodeTask - Falha ao decodificar PNG");
			return;
		}

		int width = 0;
		int height = 0;
		CefRefPtr<CefBinaryValue> bitmap_data = image->GetAsBitmap(
			1.0f,
			CEF_COLOR_TYPE_RGBA_8888,
			CEF_ALPHA_TYPE_PREMULTIPLIED,
			width,
			height);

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

		std::vector<uint8_t> rgba(expected_size);
		bitmap_data->GetData(rgba.data(), expected_size, 0);

		// Despremultiplicar alpha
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

		// Armazenar no slot correto
		{
			std::lock_guard<std::mutex> lock(g_slots[slot_id_].mutex);
			g_slots[slot_id_].favicon_rgba = std::move(rgba);
			g_slots[slot_id_].favicon_w = width;
			g_slots[slot_id_].favicon_h = height;
			g_slots[slot_id_].favicon_changed = true;
		}

		DebugLogFormat("[TinyCEF] FaviconDecodeTask - Slot %d RGBA: %dx%d (%zu bytes)",
			slot_id_, width, expected_size);
	}

private:
	std::vector<uint8_t> png_data_;
	int slot_id_;
	IMPLEMENT_REFCOUNTING(FaviconDecodeTask);
};

// ============================================================
// Favicon Downloader
// ============================================================
class FaviconDownloader : public CefURLRequestClient
{
public:
	FaviconDownloader(int slot_id) : m_slot_id(slot_id), m_complete(false) {}

	~FaviconDownloader()
	{
		m_data.clear();
		m_data.shrink_to_fit();
	}

	void OnRequestComplete(CefRefPtr<CefURLRequest> request) override
	{
		m_complete = true;

		if (request->GetRequestStatus() == UR_SUCCESS &&
			request->GetResponse()->GetStatus() == 200)
		{
			DebugLogFormat("[TinyCEF] Favicon baixado - %zu bytes (slot %d)", m_data.size(), m_slot_id);
			CefPostTask(TID_UI, new FaviconDecodeTask(std::move(m_data), m_slot_id));
		}
		else
		{
			DebugLogFormat("[TinyCEF] Falha ao baixar favicon - Status: %d (slot %d)",
				request->GetRequestStatus(), m_slot_id);
		}

		m_data.clear();
		m_data.shrink_to_fit();
	}

	void OnDownloadData(CefRefPtr<CefURLRequest> request,
		const void* data,
		size_t data_length) override
	{
		const uint8_t* bytes = static_cast<const uint8_t*>(data);
		const size_t MAX_FAVICON_SIZE = 512 * 1024;

		if (m_data.size() + data_length > MAX_FAVICON_SIZE) return;

		m_data.insert(m_data.end(), bytes, bytes + data_length);
	}

	void OnDownloadProgress(CefRefPtr<CefURLRequest> request, int64_t current, int64_t total) override {}
	void OnUploadProgress(CefRefPtr<CefURLRequest> request, int64_t current, int64_t total) override {}

	bool GetAuthCredentials(bool isProxy,
		const CefString& host, int port,
		const CefString& realm, const CefString& scheme,
		CefRefPtr<CefAuthCallback> callback) override {
		return false;
	}

	int m_slot_id;
	std::vector<uint8_t> m_data;
	bool m_complete;

	IMPLEMENT_REFCOUNTING(FaviconDownloader);
};

// ============================================================
// TinyCEFClient
// ============================================================
TinyCEFClient::TinyCEFClient(int width, int height, int slot_id)
	: m_slot_id(slot_id)
	, m_width(width)
	, m_height(height)
	, m_browser(nullptr)
{
	DebugLogFormat("[TinyCEF] TinyCEFClient::Constructor - Slot %d %dx%d", slot_id, width, height);
}

TinyCEFClient::~TinyCEFClient()
{
	DebugLogFormat("[TinyCEF] TinyCEFClient::Destructor - Slot %d", m_slot_id);
	m_browser = nullptr;
}

// ============================================================
// CefLifeSpanHandler
// ============================================================
void TinyCEFClient::OnAfterCreated(CefRefPtr<CefBrowser> browser)
{
	DebugLogFormat("[TinyCEF] OnAfterCreated - Slot %d", m_slot_id);

	if (!m_browser)
	{
		m_browser = browser;
	}

	// Registrar no slot
	g_slots[m_slot_id].browser = browser;
	g_slots[m_slot_id].created = true;

	if (browser)
	{
		g_slots[m_slot_id].can_go_back = browser->CanGoBack();
		g_slots[m_slot_id].can_go_forward = browser->CanGoForward();
	}
}

bool TinyCEFClient::DoClose(CefRefPtr<CefBrowser> browser)
{
	DebugLogFormat("[TinyCEF] DoClose - Slot %d", m_slot_id);
	return false;
}

void TinyCEFClient::OnBeforeClose(CefRefPtr<CefBrowser> browser)
{
	DebugLogFormat("[TinyCEF] OnBeforeClose - Slot %d", m_slot_id);

	m_favicon_url.clear();

	// Limpar estado do slot
	{
		std::lock_guard<std::mutex> lock(g_slots[m_slot_id].mutex);
		g_slots[m_slot_id].favicon_rgba.clear();
		g_slots[m_slot_id].favicon_rgba.shrink_to_fit();
		g_slots[m_slot_id].favicon_w = 0;
		g_slots[m_slot_id].favicon_h = 0;
		g_slots[m_slot_id].favicon_changed = false;
	}

	m_browser = nullptr;
	g_slots[m_slot_id].browser = nullptr;
	g_slots[m_slot_id].created = false;
	g_slots[m_slot_id].can_go_back = false;
	g_slots[m_slot_id].can_go_forward = false;
	g_slots[m_slot_id].active = false;
	m_favicon_downloader = nullptr;

	// Limpar bridge do slot
	TinyCEFBridge_Cleanup(m_slot_id);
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
	DebugLogFormat("[TinyCEF] OnBeforePopup - Slot %d URL: %s", m_slot_id, url.c_str());

	// chrome-extension:// URLs (uBlock options, etc.)
	// Navegar no browser principal ao inves de bloquear
	if (url.find("chrome-extension://") == 0)
	{
		if (browser && frame)
		{
			DebugLogFormat("[TinyCEF] OnBeforePopup - Navegando chrome-extension no slot %d", m_slot_id);
			frame->LoadURL(target_url);
		}
		return true; // bloqueia popup, mas navega no frame
	}

	// Popups normais: navegar no frame principal
	if (browser && frame)
	{
		frame->LoadURL(target_url);
	}

	return true;
}

// ============================================================
// CefRenderHandler
// ============================================================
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

bool TinyCEFClient::GetScreenPoint(CefRefPtr<CefBrowser> browser, int viewX, int viewY, int& screenX, int& screenY)
{
	screenX = viewX;
	screenY = viewY;
	return true;
}

bool TinyCEFClient::GetScreenInfo(CefRefPtr<CefBrowser> browser, CefScreenInfo& screen_info)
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
	DebugLogFormat("[TinyCEF] OnPopupShow - Slot %d %s", m_slot_id, show ? "true" : "false");
}

void TinyCEFClient::OnPopupSize(CefRefPtr<CefBrowser> browser, const CefRect& rect)
{
	DebugLogFormat("[TinyCEF] OnPopupSize - Slot %d %dx%d", m_slot_id, rect.width, rect.height);
}

void TinyCEFClient::OnPaint(CefRefPtr<CefBrowser> browser,
	PaintElementType type,
	const RectList& dirtyRects,
	const void* buffer,
	int width,
	int height)
{
	if (type != PET_VIEW) return;
	if (!buffer || width <= 0 || height <= 0) return;

	const uint8_t* src = static_cast<const uint8_t*>(buffer);
	size_t pixelCount = width * height;

	thread_local std::vector<uint8_t> rgba;

	size_t required_size = pixelCount * 4;
	if (rgba.capacity() < required_size)
	{
		rgba.reserve(required_size);
	}
	rgba.resize(required_size);

	// Conversao BGRA -> RGBA
	for (size_t i = 0; i < pixelCount; i++)
	{
		size_t idx = i * 4;
		rgba[idx + 0] = src[idx + 2]; // R = B
		rgba[idx + 1] = src[idx + 1]; // G = G
		rgba[idx + 2] = src[idx + 0]; // B = R
		rgba[idx + 3] = src[idx + 3]; // A = A
	}

	// Enviar pro bridge do SLOT correto
	TinyCEFBridge_SetFrame(m_slot_id, rgba.data(), width, height);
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
	int x, int y)
{
	return false;
}

void TinyCEFClient::UpdateDragCursor(CefRefPtr<CefBrowser> browser, DragOperation operation)
{
}

// ============================================================
// CefLoadHandler
// ============================================================
void TinyCEFClient::OnLoadEnd(CefRefPtr<CefBrowser> browser,
	CefRefPtr<CefFrame> frame,
	int httpStatusCode)
{
	if (frame->IsMain())
	{
		DebugLogFormat("[TinyCEF] OnLoadEnd - Slot %d Status: %d", m_slot_id, httpStatusCode);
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
		DebugLogFormat("[TinyCEF] OnLoadError - Slot %d URL: %s, Erro: %s",
			m_slot_id, url.c_str(), error.c_str());
	}
}

void TinyCEFClient::OnLoadingStateChange(CefRefPtr<CefBrowser> browser,
	bool isLoading,
	bool canGoBack,
	bool canGoForward)
{
	g_slots[m_slot_id].can_go_back = canGoBack;
	g_slots[m_slot_id].can_go_forward = canGoForward;
}

// ============================================================
// CefDisplayHandler (per-slot state)
// ============================================================
void TinyCEFClient::OnAddressChange(CefRefPtr<CefBrowser> browser,
	CefRefPtr<CefFrame> frame,
	const CefString& url)
{
	if (frame->IsMain())
	{
		std::lock_guard<std::mutex> lock(g_slots[m_slot_id].mutex);
		g_slots[m_slot_id].current_url = url.ToString();
		g_slots[m_slot_id].url_changed = true;
	}
}

void TinyCEFClient::OnTitleChange(CefRefPtr<CefBrowser> browser, const CefString& title)
{
	std::lock_guard<std::mutex> lock(g_slots[m_slot_id].mutex);
	g_slots[m_slot_id].current_title = title.ToString();
	g_slots[m_slot_id].title_changed = true;
}

void TinyCEFClient::OnFaviconURLChange(CefRefPtr<CefBrowser> browser,
	const std::vector<CefString>& icon_urls)
{
	if (icon_urls.empty()) return;

	std::string favicon_url = icon_urls[0].ToString();
	if (favicon_url == m_favicon_url) return;

	m_favicon_url = favicon_url;
	DownloadFavicon(favicon_url);
}

void TinyCEFClient::DownloadFavicon(const std::string& url)
{
	DebugLogFormat("[TinyCEF] DownloadFavicon - Slot %d: %s", m_slot_id, url.c_str());

	CefRefPtr<CefRequest> request = CefRequest::Create();
	request->SetURL(url);
	request->SetMethod("GET");

	m_favicon_downloader = new FaviconDownloader(m_slot_id);
	CefURLRequest::Create(request, m_favicon_downloader, nullptr);
}

// ============================================================
// CefRequestHandler - OnBeforeBrowse
// ============================================================
bool TinyCEFClient::OnBeforeBrowse(CefRefPtr<CefBrowser> browser,
	CefRefPtr<CefFrame> frame,
	CefRefPtr<CefRequest> request,
	bool user_gesture,
	bool is_redirect)
{
	return false;
}

// ============================================================
// ExtensionFileResourceHandler
// Serve arquivos de extensao do disco, contornando o bloqueio
// do sistema de extensoes do Chromium para browsers OSR
// ============================================================
class ExtensionFileResourceHandler : public CefResourceHandler
{
public:
	ExtensionFileResourceHandler(const std::string& file_path, const std::string& mime_type)
		: m_file_path(file_path)
		, m_mime_type(mime_type)
		, m_offset(0)
		, m_file_size(0)
	{
	}

	bool Open(CefRefPtr<CefRequest> request,
		bool& handle_request,
		CefRefPtr<CefCallback> callback) override
	{
		handle_request = false;

		HANDLE hFile = CreateFileA(m_file_path.c_str(),
			GENERIC_READ, FILE_SHARE_READ,
			NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

		if (hFile == INVALID_HANDLE_VALUE)
		{
			DebugLogFormat("[TinyCEF] ExtFileHandler - Arquivo nao encontrado: %s", m_file_path.c_str());
			return false;
		}

		m_file_size = GetFileSize(hFile, NULL);
		CloseHandle(hFile);

		m_offset = 0;
		handle_request = true;

		DebugLogFormat("[TinyCEF] ExtFileHandler - Open OK: %s (%lu bytes)", m_file_path.c_str(), m_file_size);
		return true;
	}

	void GetResponseHeaders(CefRefPtr<CefResponse> response,
		int64_t& response_length,
		CefString& redirectUrl) override
	{
		response->SetStatus(200);
		response->SetStatusText("OK");
		response->SetMimeType(m_mime_type);
		response->SetHeaderByName("access-control-allow-origin", "*", true);
		response_length = (int64_t)m_file_size;
	}

	bool Read(void* data_out,
		int bytes_to_read,
		int& bytes_read,
		CefRefPtr<CefResourceReadCallback> callback) override
	{
		bytes_read = 0;

		if (m_offset >= (size_t)m_file_size)
		{
			return false;
		}

		HANDLE hFile = CreateFileA(m_file_path.c_str(),
			GENERIC_READ, FILE_SHARE_READ,
			NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

		if (hFile == INVALID_HANDLE_VALUE)
		{
			bytes_read = -1;
			return false;
		}

		LARGE_INTEGER li;
		li.QuadPart = (LONGLONG)m_offset;
		SetFilePointer(hFile, li.LowPart, &li.HighPart, FILE_BEGIN);

		DWORD bytesRead = 0;
		BOOL ok = ReadFile(hFile, data_out, (DWORD)bytes_to_read, &bytesRead, NULL);
		CloseHandle(hFile);

		if (!ok)
		{
			bytes_read = -1;
			return false;
		}

		m_offset += bytesRead;
		bytes_read = (int)bytesRead;

		if (bytes_read == 0)
		{
			return false;
		}

		return true;
	}

	bool Skip(int64_t bytes_to_skip,
		int64_t& bytes_skipped,
		CefRefPtr<CefResourceSkipCallback> callback) override
	{
		m_offset += (size_t)bytes_to_skip;
		bytes_skipped = bytes_to_skip;
		return true;
	}

	void Cancel() override
	{
		m_offset = 0;
	}

private:
	std::string m_file_path;
	std::string m_mime_type;
	size_t m_offset;
	DWORD m_file_size;

	IMPLEMENT_REFCOUNTING(ExtensionFileResourceHandler);
};

// ============================================================
// ExtensionResourceRequestHandler
// Intercepta requisicoes chrome-extension:// e serve arquivos
// do disco via ExtensionFileResourceHandler
// ============================================================
class ExtensionResourceRequestHandler : public CefResourceRequestHandler
{
public:
	ExtensionResourceRequestHandler() {}

	virtual CefRefPtr<CefResourceHandler> GetResourceHandler(
		CefRefPtr<CefBrowser> browser,
		CefRefPtr<CefFrame> frame,
		CefRefPtr<CefRequest> request) override
	{
		std::string url = request->GetURL().ToString();

		if (url.find("chrome-extension://") != 0)
		{
			return nullptr;
		}

		if (g_extension_dir.empty())
		{
			return nullptr;
		}

		// Parse: chrome-extension://<id>/<path>
		const char* prefix = "chrome-extension://";
		size_t prefix_len = strlen(prefix);
		size_t slash = url.find('/', prefix_len);

		if (slash == std::string::npos)
		{
			return nullptr;
		}

		std::string ext_id = url.substr(prefix_len, slash - prefix_len);
		std::string rel_path = url.substr(slash + 1);

		if (!g_ublock_extension_id.empty() && ext_id != g_ublock_extension_id)
		{
			return nullptr;
		}

		// Converter path (forward slashes -> backslashes)
		std::string file_path = g_extension_dir + "\\";
		for (size_t i = 0; i < rel_path.size(); i++)
		{
			if (rel_path[i] == '/')
			{
				file_path += '\\';
			}
			else
			{
				file_path += rel_path[i];
			}
		}

		// Remover query string (chrome adiciona ?v=timestamp)
		size_t query = file_path.find('?');
		if (query != std::string::npos)
		{
			file_path = file_path.substr(0, query);
		}

		DWORD attrs = GetFileAttributesA(file_path.c_str());
		if (attrs == INVALID_FILE_ATTRIBUTES)
		{
			DebugLogFormat("[TinyCEF] ExtResReqHandler - Arquivo nao existe: %s", file_path.c_str());
			return nullptr;
		}

		std::string mime = GetExtensionMimeType(file_path);
		DebugLogFormat("[TinyCEF] ExtResReqHandler - Servindo: %s (%s)", file_path.c_str(), mime.c_str());

		return new ExtensionFileResourceHandler(file_path, mime);
	}

private:
	static std::string GetExtensionMimeType(const std::string& path)
	{
		std::string ext;
		size_t dot = path.rfind('.');
		if (dot != std::string::npos)
		{
			ext = path.substr(dot);
		}

		for (size_t i = 0; i < ext.size(); i++)
		{
			ext[i] = (char)tolower((unsigned char)ext[i]);
		}

		if (ext == ".html" || ext == ".htm") return "text/html";
		if (ext == ".css") return "text/css";
		if (ext == ".js") return "application/javascript";
		if (ext == ".json") return "application/json";
		if (ext == ".png") return "image/png";
		if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
		if (ext == ".gif") return "image/gif";
		if (ext == ".svg") return "image/svg+xml";
		if (ext == ".ico") return "image/x-icon";
		if (ext == ".woff") return "font/woff";
		if (ext == ".woff2") return "font/woff2";
		if (ext == ".ttf") return "font/ttf";
		if (ext == ".eot") return "application/vnd.ms-fontobject";
		if (ext == ".xml") return "application/xml";
		if (ext == ".txt") return "text/plain";
		if (ext == ".webp") return "image/webp";
		if (ext == ".mp3") return "audio/mpeg";
		if (ext == ".mp4") return "video/mp4";
		if (ext == ".webm") return "video/webm";
		if (ext == ".wasm") return "application/wasm";
		return "application/octet-stream";
	}

	IMPLEMENT_REFCOUNTING(ExtensionResourceRequestHandler);
};

// Instancia estatica compartilhada
static CefRefPtr<ExtensionResourceRequestHandler> g_ext_request_handler = nullptr;

// ============================================================
// CefRequestHandler - GetResourceRequestHandler
// ============================================================
CefRefPtr<CefResourceRequestHandler> TinyCEFClient::GetResourceRequestHandler(
	CefRefPtr<CefBrowser> browser,
	CefRefPtr<CefFrame> frame,
	CefRefPtr<CefRequest> request,
	bool is_navigation,
	bool is_download,
	const CefString& request_initiator,
	bool& disable_default_handling)
{
	std::string url = request->GetURL().ToString();

	if (url.find("chrome-extension://") != 0)
	{
		return nullptr;
	}

	if (g_extension_dir.empty())
	{
		return nullptr;
	}

	if (!g_ext_request_handler)
	{
		g_ext_request_handler = new ExtensionResourceRequestHandler();
	}

	return g_ext_request_handler;
}