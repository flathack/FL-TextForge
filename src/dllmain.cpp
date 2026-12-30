#include <windows.h>

#include <string>
#include <vector>

#include "files.h"
#include "resource_hook.h"
#include "text_file.h"

namespace
{
std::wstring ModulePath(HMODULE module)
{
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(module, path, MAX_PATH);
    return path;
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
        // TextPacker.exe recognizes this DLL by the next text, so do not change it.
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
