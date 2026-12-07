// tinycef_paths.h
// Central place for every on-disk location used by TinyCEF.
//
//   %LOCALAPPDATA%\TinyBox_OS\App Box\TinyCEF          <- Root()   (libcef.dll, TinyCEF-SP.exe, *.pak,
//                                                                    icudtl.dat, locales\, extensions\ ...)
//   %LOCALAPPDATA%\TinyBox_OS\App Box\TinyCEF\Cache    <- Cache()  (CEF cache / user data)
//
// Only TinyCEF.dll itself stays next to the game executable.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <KnownFolders.h>
#include <ShlObj_core.h>
#include <string>

namespace TinyCEFPaths
{
    // %LOCALAPPDATA% (Unicode-safe, works with non-ASCII user names)
    inline std::wstring LocalAppData()
    {
        std::wstring result;
        PWSTR p = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_DEFAULT, nullptr, &p)) && p)
            result = p;
        if (p) CoTaskMemFree(p);
        return result;
    }

    // C:\Users\<user>\AppData\Local\TinyBox_OS\App Box\TinyCEF
    inline std::wstring Root()
    {
        std::wstring base = LocalAppData();
        if (base.empty()) return L"";
        return base + L"\\TinyBox_OS\\App Box\\TinyCEF";
    }

    // C:\Users\<user>\AppData\Local\TinyBox_OS\App Box\TinyCEF\Cache
    inline std::wstring Cache()
    {
        std::wstring root = Root();
        if (root.empty()) return L"";
        return root + L"\\Cache";
    }

    // Creates the directory and all missing parents.
    inline bool EnsureDir(const std::wstring& dir)
    {
        if (dir.empty()) return false;
        int r = SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
        return r == ERROR_SUCCESS || r == ERROR_ALREADY_EXISTS || r == ERROR_FILE_EXISTS;
    }

    inline bool FileExists(const std::wstring& path)
    {
        DWORD a = GetFileAttributesW(path.c_str());
        return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
    }

    inline bool DirExists(const std::wstring& path)
    {
        DWORD a = GetFileAttributesW(path.c_str());
        return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
    }

    inline std::string ToUtf8(const std::wstring& w)
    {
        if (w.empty()) return "";
        int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
        std::string s(n, '\0');
        WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
        return s;
    }
}