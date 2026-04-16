// tinycef_app.cpp
#include "tinycef_app.h"
#include "include/cef_command_line.h"
#include "include/cef_v8.h"
#include "include/wrapper/cef_helpers.h"
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <Windows.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <bcrypt.h>
#include <stdio.h>
#include <mutex>

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "bcrypt.lib")

// ═══════════════════════════════════════════════════════════════
// Globals compartilhados
// ═══════════════════════════════════════════════════════════════
std::string g_ublock_extension_id = "";
std::string g_ublock_extension_id_source = "";
std::string g_extension_dir = "";
static CefRefPtr<CefRequestContext> g_extension_context;
static std::mutex g_extension_context_mutex;

void TinyCEF_SetExtensionContext(CefRefPtr<CefRequestContext> ctx)
{
    std::lock_guard<std::mutex> lock(g_extension_context_mutex);
    g_extension_context = ctx;
    // Opcional: colocar seu LogDebug aqui
}

CefRefPtr<CefRequestContext> TinyCEF_GetExtensionContext()
{
    std::lock_guard<std::mutex> lock(g_extension_context_mutex);
    return g_extension_context;
}

// ═══════════════════════════════════════════════════════════════
// Helpers de logging (single-line)
// ═══════════════════════════════════════════════════════════════
static void LogDebug(const char* msg)
{
    OutputDebugStringA(msg);
    OutputDebugStringA("\n");
}

static void LogDebugFormat(const char* format, ...)
{
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    LogDebug(buffer);
}

static void LogDebugString(const std::string& msg)
{
    OutputDebugStringA(msg.c_str());
    OutputDebugStringA("\n");
}

// ═══════════════════════════════════════════════════════════════
// Funcoes auxiliares
// ═══════════════════════════════════════════════════════════════
static std::string GetTinyCEFDirectory()
{
    char dllPath[MAX_PATH];
    HMODULE hModule = NULL;

    if (GetModuleHandleExA(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        (LPCSTR)&GetTinyCEFDirectory,
        &hModule))
    {
        GetModuleFileNameA(hModule, dllPath, MAX_PATH);
    }
    else
    {
        hModule = GetModuleHandleA("TinyCEF.dll");
        if (hModule)
        {
            GetModuleFileNameA(hModule, dllPath, MAX_PATH);
        }
        else
        {
            GetModuleFileNameA(NULL, dllPath, MAX_PATH);
        }
    }

    std::string path = dllPath;
    size_t lastSlash = path.find_last_of("\\/");
    if (lastSlash != std::string::npos)
    {
        return path.substr(0, lastSlash);
    }

    return "";
}

static std::string GetLocalAppDataPath()
{
    char path[MAX_PATH];
    HRESULT hr = SHGetFolderPathA(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, path);
    if (FAILED(hr)) return "";
    return std::string(path);
}

static bool CopyDirectoryRecursive(const std::string& source, const std::string& dest)
{
    CreateDirectoryA(dest.c_str(), nullptr);

    std::string searchPath = source + "\\*";
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

    if (hFind == INVALID_HANDLE_VALUE) return false;

    do
    {
        std::string fileName = findData.cFileName;
        if (fileName == "." || fileName == "..") continue;

        std::string sourcePath = source + "\\" + fileName;
        std::string destPath = dest + "\\" + fileName;

        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            CopyDirectoryRecursive(sourcePath, destPath);
        }
        else
        {
            CopyFileA(sourcePath.c_str(), destPath.c_str(), FALSE);
        }
    } while (FindNextFileA(hFind, &findData));

    FindClose(hFind);
    return true;
}

// ═══════════════════════════════════════════════════════════════
// Leitura simples de JSON (sem dependencia externa)
// ═══════════════════════════════════════════════════════════════
static std::string ExtractJsonStringValue(const std::string& json, const std::string& key)
{
    // Procura por "key" : "value" ou "key": "value"
    std::string searchKey = "\"" + key + "\"";
    size_t keyPos = json.find(searchKey);
    if (keyPos == std::string::npos) return "";

    size_t colonPos = json.find(':', keyPos + searchKey.length());
    if (colonPos == std::string::npos) return "";

    size_t startQuote = json.find('"', colonPos + 1);
    if (startQuote == std::string::npos) return "";

    size_t endQuote = json.find('"', startQuote + 1);
    if (endQuote == std::string::npos) return "";

    return json.substr(startQuote + 1, endQuote - startQuote - 1);
}

// ═══════════════════════════════════════════════════════════════
// Base64 decoder (sem dependencia externa)
// ═══════════════════════════════════════════════════════════════
static std::vector<uint8_t> Base64Decode(const std::string& input)
{
    static const std::string base64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    std::vector<uint8_t> output;
    output.reserve(input.size() * 3 / 4);

    int val = 0;
    int val_bits = -8;

    for (size_t i = 0; i < input.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(input[i]);
        if (c == '=' || c == '\n' || c == '\r' || c == ' ' || c == '\t')
            continue;

        size_t pos = base64_chars.find(c);
        if (pos == std::string::npos) continue;

        val = (val << 6) | static_cast<int>(pos);
        val_bits += 6;

        if (val_bits >= 0)
        {
            output.push_back(static_cast<uint8_t>((val >> val_bits) & 0xFF));
            val_bits -= 8;
        }
    }

    return output;
}

// ═══════════════════════════════════════════════════════════════
// Computar ID de extensao a partir da chave publica (key.json)
// Chrome/CEF usa este algoritmo para extensoes com key.json:
// 1. Base64 decode da public_key (DER SubjectPublicKeyInfo)
// 2. SHA-256 dos bytes DER
// 3. Primeiros 16 bytes -> mapeamento a-p (0->a, 1->b, ..., 15->p)
// Resultado: IDs tipo "cjpalhdlnbpafiamejdnhcphjbkeiagm" (uBlock Origin)
// ═══════════════════════════════════════════════════════════════
static std::string ComputeExtensionIDFromPublicKey(const std::string& publicKeyBase64)
{
    if (publicKeyBase64.empty()) return "";

    // Base64 decode
    std::vector<uint8_t> der = Base64Decode(publicKeyBase64);
    if (der.empty())
    {
        LogDebug("[TinyCEF] ComputeExtensionIDFromPublicKey - Base64 decode falhou");
        return "";
    }

    // SHA-256 via BCrypt
    BCRYPT_ALG_HANDLE hAlg = NULL;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0);
    if (status != 0)
    {
        LogDebug("[TinyCEF] ComputeExtensionIDFromPublicKey - BCryptOpen falhou");
        return "";
    }

    BCRYPT_HASH_HANDLE hHash = NULL;
    status = BCryptCreateHash(hAlg, &hHash, NULL, 0, NULL, 0, 0);
    if (status != 0)
    {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return "";
    }

    status = BCryptHashData(hHash, (PUCHAR)der.data(), (ULONG)der.size(), 0);
    if (status != 0)
    {
        BCryptDestroyHash(hHash);
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return "";
    }

    UCHAR hash[32];
    status = BCryptFinishHash(hHash, hash, 32, 0);
    BCryptDestroyHash(hHash);
    BCryptCloseAlgorithmProvider(hAlg, 0);

    if (status != 0) return "";

    // Converter primeiros 16 bytes para extension ID usando a-p mapping
    // Cada nibble (0-15) mapeia para 'a'-'p'
    char id[33];
    for (int i = 0; i < 16; i++)
    {
        unsigned char byte = hash[i];
        id[i * 2] = 'a' + ((byte >> 4) & 0x0F); // high nibble
        id[i * 2 + 1] = 'a' + (byte & 0x0F);        // low nibble
    }
    id[32] = '\0';

    return std::string(id);
}

// ═══════════════════════════════════════════════════════════════
// Ler chave publica de key.json no diretorio da extensao
// key.json pode ter formato:
//   {"public_key": "MIIBIjAN..."}
//   {"key": "MIIBIjAN..."}
//   {"crx_key": "MIIBIjAN..."}
// O valor pode ser PEM (com headers) ou base64 puro
// ═══════════════════════════════════════════════════════════════
static std::string ReadExtensionPublicKey(const std::string& ext_dir)
{
    std::string keyJsonPath = ext_dir + "\\key.json";
    DWORD attrs = GetFileAttributesA(keyJsonPath.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES)
    {
        return "";
    }

    std::ifstream file(keyJsonPath);
    if (!file.is_open()) return "";

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string json = buffer.str();
    file.close();

    // Tentar diferentes nomes de campo
    std::string publicKey;
    std::string fields[] = { "public_key", "key", "crx_key" };
    for (int i = 0; i < 3; i++)
    {
        publicKey = ExtractJsonStringValue(json, fields[i]);
        if (!publicKey.empty()) break;
    }

    if (publicKey.empty()) return "";

    // Remover headers PEM se presentes
    std::string pemHeader = "-----BEGIN PUBLIC KEY-----";
    std::string pemFooter = "-----END PUBLIC KEY-----";
    size_t headerPos = publicKey.find(pemHeader);
    if (headerPos != std::string::npos)
    {
        size_t start = headerPos + pemHeader.length();
        size_t end = publicKey.find(pemFooter, start);
        if (end != std::string::npos)
        {
            publicKey = publicKey.substr(start, end - start);
        }
    }

    // Remover whitespace
    std::string cleaned;
    cleaned.reserve(publicKey.length());
    for (size_t i = 0; i < publicKey.length(); i++)
    {
        char c = publicKey[i];
        if (c != '\n' && c != '\r' && c != ' ' && c != '\t')
        {
            cleaned += c;
        }
    }

    return cleaned;
}

// ═══════════════════════════════════════════════════════════════
// Escanear um diretorio Extensions/ especifico
// Retorna true se encontrou o uBlock
// ═══════════════════════════════════════════════════════════════
static bool ScanExtensionsDir(const std::string& extDir)
{
    DWORD attrs = GetFileAttributesA(extDir.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES || !(attrs & FILE_ATTRIBUTE_DIRECTORY))
    {
        return false;
    }

    LogDebugFormat("[TinyCEF] ScanExtensionsDir - Escaneando: %s", extDir.c_str());

    std::string searchPath = extDir + "\\*";
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

    if (hFind == INVALID_HANDLE_VALUE) return false;

    do
    {
        std::string dirName = findData.cFileName;
        if (dirName == "." || dirName == "..") continue;
        if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;

        // Cada extensao tem subdiretorios de versao
        std::string extPath = extDir + "\\" + dirName;
        std::string versionSearch = extPath + "\\*";
        WIN32_FIND_DATAA verData;
        HANDLE hVer = FindFirstFileA(versionSearch.c_str(), &verData);

        if (hVer == INVALID_HANDLE_VALUE) continue;

        do
        {
            std::string verName = verData.cFileName;
            if (verName == "." || verName == "..") continue;
            if (!(verData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;

            std::string manifestPath = extPath + "\\" + verName + "\\manifest.json";
            DWORD mAttrs = GetFileAttributesA(manifestPath.c_str());
            if (mAttrs == INVALID_FILE_ATTRIBUTES) continue;

            std::ifstream file(manifestPath);
            if (!file.is_open()) continue;

            std::stringstream buffer;
            buffer << file.rdbuf();
            std::string manifest = buffer.str();
            file.close();

            std::string extName = ExtractJsonStringValue(manifest, "name");
            if (extName.empty()) continue;

            LogDebugFormat("[TinyCEF] ScanExtensionsDir - Extensao: %s (ID: %s)", extName.c_str(), dirName.c_str());

            std::string extLower = extName;
            std::transform(extLower.begin(), extLower.end(), extLower.begin(), ::tolower);

            if (extLower.find("ublock") != std::string::npos)
            {
                g_ublock_extension_id = dirName;
                g_ublock_extension_id_source = "scan";
                LogDebugFormat("[TinyCEF] ScanExtensionsDir - uBlock encontrado! ID: %s", dirName.c_str());

                FindClose(hVer);
                FindClose(hFind);
                return true;
            }

        } while (FindNextFileA(hVer, &verData));

        FindClose(hVer);

    } while (FindNextFileA(hFind, &findData));

    FindClose(hFind);
    return false;
}

// ═══════════════════════════════════════════════════════════════
// Computar ID de extensao a partir do path (SHA-256)
// Algoritmo do CEF/Chrome para extensoes SEM key.json:
// 1. Normaliza o path (lowercase, forward slashes, sem trailing slash)
// 2. SHA-256 do path normalizado
// 3. Primeiros 16 bytes em hex (0-9a-f) = ID (32 chars)
// ═══════════════════════════════════════════════════════════════
static std::string ComputeExtensionID(const std::string& path)
{
    std::string normalized;
    normalized.reserve(path.length());

    for (size_t i = 0; i < path.length(); i++)
    {
        char c = path[i];
        if (c == '\\') c = '/';
        normalized += static_cast<char>(tolower(static_cast<unsigned char>(c)));
    }

    while (!normalized.empty() && normalized.back() == '/')
        normalized.pop_back();

    if (normalized.empty()) return "";

    BCRYPT_ALG_HANDLE hAlg = NULL;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0);
    if (status != 0)
    {
        LogDebug("[TinyCEF] ComputeExtensionID - BCryptOpenAlgorithmProvider falhou");
        return "";
    }

    BCRYPT_HASH_HANDLE hHash = NULL;
    status = BCryptCreateHash(hAlg, &hHash, NULL, 0, NULL, 0, 0);
    if (status != 0)
    {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return "";
    }

    status = BCryptHashData(hHash, (PUCHAR)normalized.c_str(), (ULONG)normalized.length(), 0);
    if (status != 0)
    {
        BCryptDestroyHash(hHash);
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return "";
    }

    UCHAR hash[32];
    status = BCryptFinishHash(hHash, hash, 32, 0);
    BCryptDestroyHash(hHash);
    BCryptCloseAlgorithmProvider(hAlg, 0);

    if (status != 0) return "";

    // CORREÇÃO: Chromium usa encoding a-p (nibble 0→'a', 15→'p'), NÃO hex!
    // O código anterior usava sprintf "%02x" que gera "0-9a-f" — errado.
    char id[33];
    for (int i = 0; i < 16; i++)
    {
        unsigned char byte = hash[i];
        id[i * 2] = 'a' + ((byte >> 4) & 0x0F);  // high nibble
        id[i * 2 + 1] = 'a' + (byte & 0x0F);          // low nibble
    }
    id[32] = '\0';

    LogDebugFormat("[TinyCEF] ComputeExtensionID (path-SHA256 a-p) - Path: %s -> ID: %s", normalized.c_str(), id);

    return std::string(id);
}

// ═══════════════════════════════════════════════════════════════
// Detectar ID do uBlock lendo manifest.json e key.json do diretorio
// PRIORIDADE: key.json (chave publica) > path SHA-256
// ═══════════════════════════════════════════════════════════════
static bool DetectUBlockFromPath(const std::string& ext_dir)
{
    // Verificar se manifest.json existe
    std::string manifestPath = ext_dir + "\\manifest.json";
    DWORD attrs = GetFileAttributesA(manifestPath.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES)
    {
        return false;
    }

    // Ler manifest.json
    std::ifstream file(manifestPath);
    if (!file.is_open()) return false;

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string manifest = buffer.str();
    file.close();

    // Extrair nome
    std::string extName = ExtractJsonStringValue(manifest, "name");
    if (extName.empty()) return false;

    // Verificar se e uBlock
    std::string extLower = extName;
    std::transform(extLower.begin(), extLower.end(), extLower.begin(), ::tolower);

    if (extLower.find("ublock") == std::string::npos) return false;

    // E uBlock! Agora determinar o ID

    // === METODO 1 (PRIORIDADE): key.json (chave publica) ===
    // Se a extensao veio do Chrome Web Store como CRX, ela tem key.json
    // O ID e computado a partir da chave publica usando a-p mapping
    std::string publicKey = ReadExtensionPublicKey(ext_dir);
    if (!publicKey.empty())
    {
        std::string keyId = ComputeExtensionIDFromPublicKey(publicKey);
        if (!keyId.empty())
        {
            g_ublock_extension_id = keyId;
            g_ublock_extension_id_source = "key.json";
            LogDebugFormat("[TinyCEF] DetectUBlockFromPath - uBlock encontrado (key.json) em: %s", ext_dir.c_str());
            LogDebugFormat("[TinyCEF] uBlock ID (public key): %s", keyId.c_str());
            LogDebugFormat("[TinyCEF] uBlock options: chrome-extension://%s/options.html", keyId.c_str());
            return true;
        }
    }

    // === METODO 2 (FALLBACK): SHA-256 do path ===
    // Para extensoes SEM key.json, CEF usa SHA-256 do path normalizado
    std::string extId = ComputeExtensionID(ext_dir);
    if (!extId.empty())
    {
        g_ublock_extension_id = extId;
        g_ublock_extension_id_source = "sha256";
        LogDebugFormat("[TinyCEF] DetectUBlockFromPath - uBlock encontrado (path) em: %s", ext_dir.c_str());
        LogDebugFormat("[TinyCEF] uBlock ID (SHA-256): %s", extId.c_str());
        LogDebugFormat("[TinyCEF] uBlock options: chrome-extension://%s/options.html", extId.c_str());
        return true;
    }

    return false;
}

// ═══════════════════════════════════════════════════════════════
// Ler ID do uBlock do arquivo Preferences do CEF
// CEF/Chromium cria <user_data>/Default/Preferences com a lista
// de extensoes carregadas, onde a chave e o ID (32 chars a-p ou hex)
// ═══════════════════════════════════════════════════════════════
static bool ReadUBlockIDFromPreferences(const std::string& user_data_path)
{
    // Tentar Default/Preferences e Preferences
    std::string paths[] =
    {
            user_data_path + "\\Default\\Preferences",
            user_data_path + "\\Preferences"
    };

    for (int p = 0; p < 2; p++)
    {
        DWORD attrs = GetFileAttributesA(paths[p].c_str());
        if (attrs == INVALID_FILE_ATTRIBUTES) continue;

        LogDebugFormat("[TinyCEF] ReadUBlockIDFromPreferences - Lendo: %s", paths[p].c_str());

        std::ifstream file(paths[p]);
        if (!file.is_open()) continue;

        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string prefs = buffer.str();
        file.close();

        // Encontrar "extensions" -> "settings"
        std::string extKey = "\"extensions\"";
        size_t extPos = prefs.find(extKey);
        if (extPos == std::string::npos) continue;

        std::string setKey = "\"settings\"";
        size_t setPos = prefs.find(setKey, extPos);
        if (setPos == std::string::npos) continue;

        // Encontrar o { apos "settings"
        size_t braceStart = prefs.find('{', setPos + setKey.length());
        if (braceStart == std::string::npos) continue;

        // Encontrar o } correspondente
        int depth = 1;
        size_t pos = braceStart + 1;
        size_t braceEnd = std::string::npos;

        while (pos < prefs.length() && depth > 0)
        {
            if (prefs[pos] == '{') depth++;
            else if (prefs[pos] == '}')
            {
                depth--;
                if (depth == 0) braceEnd = pos;
            }
            pos++;
        }

        if (braceEnd == std::string::npos) continue;

        std::string settingsBlock = prefs.substr(braceStart + 1, braceEnd - braceStart - 1);

        // Procurar por chaves que sao IDs de extensao (32 chars)
        size_t searchFrom = 0;
        while (searchFrom < settingsBlock.length())
        {
            // Achar proxima chave quoted
            size_t keyQuote = settingsBlock.find('"', searchFrom);
            if (keyQuote == std::string::npos) break;

            size_t keyEndQuote = settingsBlock.find('"', keyQuote + 1);
            if (keyEndQuote == std::string::npos) break;

            std::string extId = settingsBlock.substr(keyQuote + 1, keyEndQuote - keyQuote - 1);

            // IDs de extensao tem 32 chars
            if (extId.length() != 32)
            {
                searchFrom = keyEndQuote + 1;
                continue;
            }

            // Validar: chars a-p ou 0-9a-f
            bool validAp = true;
            bool validHex = true;
            for (size_t c = 0; c < extId.length(); c++)
            {
                char ch = extId[c];
                bool isAp = (ch >= 'a' && ch <= 'p');
                bool isHexChar = ((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'));
                if (!isAp) validAp = false;
                if (!isHexChar) validHex = false;
            }
            if (!validAp && !validHex)
            {
                searchFrom = keyEndQuote + 1;
                continue;
            }

            // Procurar "manifest" depois desse ID
            size_t manifestPos = settingsBlock.find("\"manifest\"", keyEndQuote);
            if (manifestPos == std::string::npos)
            {
                searchFrom = keyEndQuote + 1;
                continue;
            }

            // Procurar "name" dentro do manifest
            size_t namePos = settingsBlock.find("\"name\"", manifestPos);
            if (namePos == std::string::npos)
            {
                searchFrom = keyEndQuote + 1;
                continue;
            }

            // Extrair valor do name
            size_t nameColon = settingsBlock.find(':', namePos);
            if (nameColon == std::string::npos)
            {
                searchFrom = keyEndQuote + 1;
                continue;
            }

            size_t nameStart = settingsBlock.find('"', nameColon + 1);
            if (nameStart == std::string::npos)
            {
                searchFrom = keyEndQuote + 1;
                continue;
            }

            size_t nameEnd = settingsBlock.find('"', nameStart + 1);
            if (nameEnd == std::string::npos)
            {
                searchFrom = keyEndQuote + 1;
                continue;
            }

            std::string extName = settingsBlock.substr(nameStart + 1, nameEnd - nameStart - 1);

            LogDebugFormat("[TinyCEF] ReadUBlockIDFromPreferences - Extensao: %s (ID: %s)", extName.c_str(), extId.c_str());

            // Checar se e uBlock
            std::string extLower = extName;
            std::transform(extLower.begin(), extLower.end(), extLower.begin(), ::tolower);

            if (extLower.find("ublock") != std::string::npos)
            {
                g_ublock_extension_id = extId;
                g_ublock_extension_id_source = "preferences";
                LogDebugFormat("[TinyCEF] ReadUBlockIDFromPreferences - uBlock encontrado! ID: %s (source: %s)",
                    extId.c_str(), validAp ? "key" : "path-sha256");
                return true;
            }

            searchFrom = nameEnd + 1;
        }
    }

    return false;
}

// ═══════════════════════════════════════════════════════════════
// Detectar ID do uBlock tentando multiplos metodos
// Ordem de prioridade:
//   1. key.json (chave publica) + manifest.json - MAIS CONFIÁVEL
//   2. path SHA-256 + manifest.json - para extensoes sem key.json
//   3. Preferences JSON do CEF - pode nao existir ainda
//   4. Scan diretorios Extensions/ - fallback
// ═══════════════════════════════════════════════════════════════
void DetectUBlockExtensionID(const std::string& cache_root, const std::string& dll_dir)
{
    // Se ja encontrou, nao procurar de novo
    if (!g_ublock_extension_id.empty())
    {
        return;
    }

    LogDebug("[TinyCEF] DetectUBlockExtensionID - Iniciando busca...");

    // Metodo 1: key.json + manifest.json (caminho de destino/LocalAppData)
    std::string ext_dest = cache_root + "\\extensions\\ublock";
    if (DetectUBlockFromPath(ext_dest))
    {
        return;
    }

    // Metodo 2: key.json + manifest.json (caminho de origem/DLL dir)
    std::string ext_source = dll_dir + "\\extensions\\ublock";
    if (DetectUBlockFromPath(ext_source))
    {
        return;
    }

    // Metodo 3: Preferences JSON (espera CEF ter escrito)
    if (ReadUBlockIDFromPreferences(cache_root))
    {
        return;
    }

    // Metodo 4: Scan diretorios Extensions/ (fallback)
    if (ScanExtensionsDir(cache_root + "\\Extensions")) return;
    if (ScanExtensionsDir(cache_root + "\\Default\\Extensions")) return;
    if (ScanExtensionsDir(cache_root + "\\cache\\Extensions")) return;
    if (ScanExtensionsDir(dll_dir + "\\Extensions")) return;
    if (ScanExtensionsDir(dll_dir + "\\Default\\Extensions")) return;

    LogDebug("[TinyCEF] DetectUBlockExtensionID - uBlock nao encontrado");
    LogDebug("[TinyCEF] DetectUBlockExtensionID - Use tinycef_set_ublock_id() para definir manualmente");
}

// ═══════════════════════════════════════════════════════════════
// Forcar re-deteccao do ID do uBlock
// Usado quando o Preferences JSON ainda nao existia na primeira tentativa
// ═══════════════════════════════════════════════════════════════
void ForceRedetectUBlockID(const std::string& cache_root, const std::string& dll_dir)
{
    std::string oldId = g_ublock_extension_id;
    std::string oldSource = g_ublock_extension_id_source;

    g_ublock_extension_id = "";
    g_ublock_extension_id_source = "";

    LogDebugFormat("[TinyCEF] ForceRedetectUBlockID - Re-detecting (old: %s via %s)...",
        oldId.empty() ? "(vazio)" : oldId.c_str(),
        oldSource.empty() ? "(nenhum)" : oldSource.c_str());

    // Tentar Preferences primeiro (agora deve existir)
    if (ReadUBlockIDFromPreferences(cache_root))
    {
        LogDebugFormat("[TinyCEF] ForceRedetectUBlockID - Novo ID via Preferences: %s",
            g_ublock_extension_id.c_str());
        return;
    }

    // Tentar detect via path
    std::string ext_dest = cache_root + "\\extensions\\ublock";
    if (DetectUBlockFromPath(ext_dest))
    {
        LogDebugFormat("[TinyCEF] ForceRedetectUBlockID - Novo ID via path: %s",
            g_ublock_extension_id.c_str());
        return;
    }

    std::string ext_source = dll_dir + "\\extensions\\ublock";
    if (DetectUBlockFromPath(ext_source))
    {
        LogDebugFormat("[TinyCEF] ForceRedetectUBlockID - Novo ID via path: %s",
            g_ublock_extension_id.c_str());
        return;
    }

    // Se nao encontrou nada, restaurar o antigo
    if (!oldId.empty())
    {
        g_ublock_extension_id = oldId;
        g_ublock_extension_id_source = oldSource;
        LogDebugFormat("[TinyCEF] ForceRedetectUBlockID - Nenhum ID novo encontrado, mantendo: %s",
            oldId.c_str());
    }
    else
    {
        LogDebug("[TinyCEF] ForceRedetectUBlockID - uBlock nao encontrado");
    }
}

// ═══════════════════════════════════════════════════════════════
// TinyCEFApp
// ═══════════════════════════════════════════════════════════════
void TinyCEFApp::OnRegisterCustomSchemes(CefRawPtr<CefSchemeRegistrar> registrar)
{
    registrar->AddCustomScheme("chrome-extension",
        CEF_SCHEME_OPTION_STANDARD |
        CEF_SCHEME_OPTION_LOCAL |
        CEF_SCHEME_OPTION_SECURE |
        CEF_SCHEME_OPTION_CORS_ENABLED |
        CEF_SCHEME_OPTION_FETCH_ENABLED);
}

void TinyCEFApp::OnBeforeCommandLineProcessing(
    const CefString& process_type,
    CefRefPtr<CefCommandLine> command_line)
{
    // ============================================================
    // CORE: CARET & INPUT
    // ============================================================
    command_line->AppendSwitch("enable-caret-browsing");
    command_line->AppendSwitchWithValue("enable-blink-features", "FocuslessSpatialNavigation");
    command_line->AppendSwitch("disable-threaded-scrolling");

    // ============================================================
    // USER DATA DIR - Forcar o CEF a usar nosso diretorio
    // ============================================================
    std::string _appdata = GetLocalAppDataPath();
    if (!_appdata.empty())
    {
        std::string userDataDir = _appdata + "\\TinyBox_OS\\TinyCEF";
        command_line->AppendSwitchWithValue("user-data-dir", userDataDir);
        LogDebugFormat("[TinyCEF] user-data-dir: %s", userDataDir.c_str());
    }

    // Detectar se somos o processo principal do browser
    std::string procType = process_type.ToString();
    bool is_browser_process = procType.empty();

    // ============================================================
    // EXTENSION SETUP - COPIA PARA LOCALAPPDATA (so no processo browser)
    // ============================================================
    if (is_browser_process)
    {
        std::string dll_dir = GetTinyCEFDirectory();
        std::string extension_source = dll_dir + "\\extensions\\ublock";
        std::string appdata = GetLocalAppDataPath();
        std::string extension_dest = appdata + "\\TinyBox_OS\\TinyCEF\\extensions\\ublock";

        LogDebugFormat("[TinyCEF] Source extension: %s", extension_source.c_str());
        LogDebugFormat("[TinyCEF] Dest extension: %s", extension_dest.c_str());

        DWORD attrs = GetFileAttributesA(extension_source.c_str());
        if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY))
        {
            std::string manifest_dest = extension_dest + "\\manifest.json";
            DWORD manifest_attrs = GetFileAttributesA(manifest_dest.c_str());

            if (manifest_attrs == INVALID_FILE_ATTRIBUTES)
            {
                LogDebug("[TinyCEF] Copying extension to LocalAppData...");

                std::string dest_parent = appdata + "\\TinyBox_OS\\TinyCEF\\extensions";
                CreateDirectoryA((appdata + "\\TinyBox_OS").c_str(), nullptr);
                CreateDirectoryA((appdata + "\\TinyBox_OS\\TinyCEF").c_str(), nullptr);
                CreateDirectoryA(dest_parent.c_str(), nullptr);

                if (CopyDirectoryRecursive(extension_source, extension_dest))
                {
                    LogDebug("[TinyCEF] Extension copied successfully");
                }
                else
                {
                    LogDebug("[TinyCEF] WARNING: Failed to copy extension");
                }
            }
            else
            {
                LogDebug("[TinyCEF] Extension already exists in LocalAppData");
            }

            manifest_attrs = GetFileAttributesA(manifest_dest.c_str());
            if (manifest_attrs != INVALID_FILE_ATTRIBUTES)
            {
                command_line->AppendSwitchWithValue("load-extension", extension_dest);
                command_line->AppendSwitchWithValue("disable-extensions-except", extension_dest);

                g_extension_dir = extension_dest;

                // ============================================================
                // COMPUTAR ID DA EXTENSAO
                // PRIORIDADE: key.json (chave publica) > path SHA-256
                // ============================================================
                bool idFound = false;

                // Tentar key.json primeiro (Chrome Web Store extensions)
                std::string publicKey = ReadExtensionPublicKey(extension_dest);
                if (!publicKey.empty())
                {
                    std::string keyId = ComputeExtensionIDFromPublicKey(publicKey);
                    if (!keyId.empty())
                    {
                        g_ublock_extension_id = keyId;
                        g_ublock_extension_id_source = "key.json";
                        LogDebugFormat("[TinyCEF] uBlock ID (key.json/public key): %s", keyId.c_str());
                        LogDebugFormat("[TinyCEF] uBlock options: chrome-extension://%s/options.html", keyId.c_str());
                        idFound = true;
                    }
                    else
                    {
                        LogDebug("[TinyCEF] WARNING: key.json found but ID computation failed");
                    }
                }
                else
                {
                    LogDebug("[TinyCEF] key.json nao encontrado, usando path SHA-256");
                }

                // Fallback: SHA-256 do path
                if (!idFound)
                {
                    std::string pathId = ComputeExtensionID(extension_dest);
                    if (!pathId.empty())
                    {
                        g_ublock_extension_id = pathId;
                        g_ublock_extension_id_source = "sha256";
                        LogDebugFormat("[TinyCEF] uBlock ID (path SHA-256): %s", pathId.c_str());
                        LogDebugFormat("[TinyCEF] uBlock options: chrome-extension://%s/options.html", pathId.c_str());
                    }
                }

                LogDebugFormat("[TinyCEF] Loading extension from: %s", extension_dest.c_str());
                LogDebug("[TinyCEF] Extension loaded successfully");
            }
            else
            {
                LogDebug("[TinyCEF] WARNING: Extension not found after copy");
            }
        }
        else
        {
            LogDebug("[TinyCEF] WARNING: Source extension directory not found");
        }
    } // is_browser_process

    command_line->AppendSwitch("no-sandbox");
    command_line->AppendSwitch("extensions-on-chrome-urls");
    command_line->AppendSwitch("disable-web-security");
    command_line->AppendSwitch("allow-running-insecure-content");
    command_line->AppendSwitch("disable-extensions-http-throttling");
    command_line->AppendSwitch("allow-file-access-from-files");

    // FLAGS PARA EXTENSOES
    command_line->AppendSwitch("allow-chrome-scheme");
    command_line->AppendSwitchWithValue("extensions-install-verification", "bootstrap");
    command_line->AppendSwitch("enable-extensions");
    command_line->AppendSwitch("disable-extensions-file-access-check");
    command_line->AppendSwitch("enable-extension-activity-logging");
    command_line->AppendSwitchWithValue("allow-extension-activity-ui", "true");
    command_line->AppendSwitch("allow-chrome-scheme-url");
    command_line->AppendSwitch("enable-experimental-extension-apis");
    command_line->AppendSwitch("disable-logging");

    // ============================================================
    // PERFORMANCE (OSR)
    // ============================================================
    if (!command_line->HasSwitch("force-device-scale-factor"))
    {
        command_line->AppendSwitchWithValue("force-device-scale-factor", "1.0");
    }

    command_line->AppendSwitch("disable-gpu-compositing");
    command_line->AppendSwitch("enable-gpu-rasterization");
    command_line->AppendSwitch("disable-frame-rate-limit");
    command_line->AppendSwitch("disable-gpu-vsync");
    command_line->AppendSwitch("disable-backgrounding-occluded-windows");
    command_line->AppendSwitch("disable-renderer-backgrounding");
    command_line->AppendSwitch("disable-background-timer-throttling");
    command_line->AppendSwitch("disable-hang-monitor");
    command_line->AppendSwitchWithValue("num-raster-threads", "4");
}

CefRefPtr<CefBrowserProcessHandler> TinyCEFApp::GetBrowserProcessHandler()
{
    return this;
}

void TinyCEFApp::OnContextInitialized()
{
    LogDebug("[TinyCEF] OnContextInitialized - CEF context inicializado");

    // Criar contexto dedicado para browsers com extensoes.
    // Usa CefRequestContextSettings padrao (cache proprio) mas herda
    // as extensoes carregadas via --load-extension do contexto global.
    // Isso evita que o contexto de extensao interfira com os browsers normais.
    CefRequestContextSettings ctx_settings;
    CefRefPtr<CefRequestContext> extension_ctx = CefRequestContext::CreateContext(
        ctx_settings, nullptr);

    if (extension_ctx)
    {
        TinyCEF_SetExtensionContext(extension_ctx);
        LogDebug("[TinyCEF] OnContextInitialized - Contexto de extensao criado");
    }
    else
    {
        LogDebug("[TinyCEF] OnContextInitialized - AVISO: Falha ao criar contexto de extensao, usando global");
        TinyCEF_SetExtensionContext(CefRequestContext::GetGlobalContext());
    }

    // Detectar ID do uBlock
    std::string appdata = GetLocalAppDataPath();
    std::string dll_dir = GetTinyCEFDirectory();
    if (!appdata.empty())
    {
        std::string cacheRoot = appdata + "\\TinyBox_OS\\TinyCEF";
        DetectUBlockExtensionID(cacheRoot, dll_dir);
    }
}

CefRefPtr<CefRenderProcessHandler> TinyCEFApp::GetRenderProcessHandler()
{
    return this;
}

void TinyCEFApp::OnWebKitInitialized()
{
}

void TinyCEFApp::OnContextCreated(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context)
{
}

void TinyCEFApp::OnContextReleased(CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context)
{
}

bool TinyCEFApp::OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,
    const CefRefPtr<CefFrame> frame,
    CefProcessId source_process,
    CefRefPtr<CefProcessMessage> message)
{
    return false;
}