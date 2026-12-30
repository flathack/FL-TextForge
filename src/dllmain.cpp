#include <windows.h>

#include <algorithm>
#include <string>
#include <vector>

#include "resource_hook.h"
#include "text_file.h"

namespace
{
bool ReadWholeFile(const std::wstring& path, std::string& out)
{
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    out.resize(GetFileSize(file, nullptr));
    DWORD read = 0;
    const bool ok = ReadFile(file, &out[0], static_cast<DWORD>(out.size()), &read, nullptr) && read == out.size();
    CloseHandle(file);
    return ok;
}

void WriteWholeFile(const std::wstring& path, const std::string& text)
{
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return; // e.g. no write access below Program Files
    DWORD written = 0;
    WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
    CloseHandle(file);
}

std::wstring ModulePath(HMODULE module)
{
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(module, path, MAX_PATH);
    return path;
}

std::string Narrow(const std::wstring& s)
{
    std::string out(s.size() * 3, '\0');
    out.resize(WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &out[0], static_cast<int>(out.size()), nullptr, nullptr));
    return out;
}

std::wstring FileName(const std::wstring& path) { return path.substr(path.find_last_of(L'\\') + 1); }
std::wstring Folder(const std::wstring& path) { return path.substr(0, path.find_last_of(L'\\') + 1); }

// <name>.txt next to the DLL, then <name>\*.txt in alphabetical order.
std::vector<std::wstring> TextFiles(const std::wstring& basePath)
{
    std::vector<std::wstring> files;
    WIN32_FIND_DATAW entry;
    const HANDLE search = FindFirstFileW((basePath + L"\\*.txt").c_str(), &entry);
    if (search != INVALID_HANDLE_VALUE)
    {
        do files.push_back(basePath + L"\\" + entry.cFileName);
        while (FindNextFileW(search, &entry));
        FindClose(search);
    }
    std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) { return lstrcmpiW(a.c_str(), b.c_str()) < 0; });
    files.insert(files.begin(), basePath + L".txt");
    return files;
}

void Start(HMODULE self)
{
    const std::wstring dllPath = ModulePath(self);
    const std::wstring basePath = dllPath.substr(0, dllPath.find_last_of(L'.')); // renaming the DLL renames its files
    const std::string dllName = Narrow(FileName(dllPath));
    std::string log = dllName + " in " + Narrow(FileName(ModulePath(nullptr))) + "\r\n";

    Texts texts;
    for (const std::wstring& path : TextFiles(basePath))
    {
        std::string bytes;
        if (ReadWholeFile(path, bytes))
        {
            ParseTextFile(bytes, Narrow(FileName(path)), texts);
            log += "Read " + Narrow(path) + "\r\n";
        }
        else
        {
            log += "Not found: " + Narrow(path) + "\r\n";
        }
    }
    log += std::to_string(texts.names.size()) + " names, " + std::to_string(texts.infocards.size()) + " infocards\r\n";

    std::string ini;
    if (!ReadWholeFile(Folder(ModulePath(nullptr)) + L"freelancer.ini", ini)) log += "PROBLEM: freelancer.ini not found\r\n";
    std::vector<std::string> dlls = ParseResourceDlls(ini);

    bool listed = false;
    for (size_t i = 0; i < dlls.size(); ++i)
    {
        const std::string name = dlls[i].substr(dlls[i].find_last_of("\\/") + 1);
        if (lstrcmpiA(name.c_str(), dllName.c_str()) != 0) continue;
        listed = true;
        const size_t base = (i + 1) << 16;
        log += "Free IDs for new texts: " + std::to_string(base + 1) + " to " + std::to_string(base + 0xFFFF) + "\r\n";
        break;
    }
    if (!listed) log += "Not listed in [Resources] of freelancer.ini: only existing texts can be replaced\r\n";

    const auto checkIds = [&](const auto& map) {
        for (const auto& [id, text] : map)
            if ((id >> 16) > dlls.size())
                texts.problems.push_back("ID " + std::to_string(id) + " belongs to no DLL in [Resources], the game cannot show it");
    };
    checkIds(texts.names);
    checkIds(texts.infocards);
    for (const std::string& problem : texts.problems) log += "PROBLEM: " + problem + "\r\n";

    if (!resource_hook::Install(std::move(texts), std::move(dlls)))
        log += "PROBLEM: this program does not load its texts in the known way, nothing was changed\r\n";
    WriteWholeFile(basePath + L".log", log);
}
} // namespace

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID processEnds)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(self);
        Start(self);
    }
    else if (reason == DLL_PROCESS_DETACH && !processEnds)
    {
        resource_hook::Uninstall();
    }
    return TRUE;
}
