#include "files.h"

#include <windows.h>

#include <algorithm>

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

bool WriteWholeFile(const std::wstring& path, const std::string& bytes)
{
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false; // e.g. no write access below Program Files
    DWORD written = 0;
    const bool ok = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr) && written == bytes.size();
    CloseHandle(file);
    return ok;
}

std::string Narrow(const std::wstring& s)
{
    std::string out(s.size() * 3, '\0');
    out.resize(WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &out[0], static_cast<int>(out.size()), nullptr, nullptr));
    return out;
}

std::wstring FileName(const std::wstring& path) { return path.substr(path.find_last_of(L'\\') + 1); }
std::wstring Folder(const std::wstring& path) { return path.substr(0, path.find_last_of(L'\\') + 1); }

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
