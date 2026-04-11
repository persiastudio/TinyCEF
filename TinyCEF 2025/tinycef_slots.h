// tinycef_slots.h - Per-browser slot definitions (shared between tinycef.cpp and tinycef_client.cpp)
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <string>
#include <vector>
#include <mutex>
#include <atomic>

#include "include/cef_browser.h"

#ifndef TINYCEF_MAX_BROWSERS
#define TINYCEF_MAX_BROWSERS 5
#endif

class TinyCEFClient;

struct BrowserSlot
{
	// Lifetime
	bool active = false;
	std::atomic<bool> created{ false };

	// Browser
	CefRefPtr<CefBrowser> browser;
	CefRefPtr<TinyCEFClient> client;

	// Dimensions
	int width = 0;
	int height = 0;

	// Navigation state (protected by mutex)
	std::string current_url;
	std::string current_title;
	bool url_changed = false;
	bool title_changed = false;
	std::atomic<bool> can_go_back{ false };
	std::atomic<bool> can_go_forward{ false };

	// Favicon
	std::vector<uint8_t> favicon_rgba;
	int favicon_w = 0;
	int favicon_h = 0;
	bool favicon_changed = false;

	// Frame target (set from GM thread, no lock needed)
	void* target_buffer = nullptr;

	// State mutex
	std::mutex mutex;
};

// Global slot array - defined in tinycef.cpp
extern BrowserSlot g_slots[TINYCEF_MAX_BROWSERS];