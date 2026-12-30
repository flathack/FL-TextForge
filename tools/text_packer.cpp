// Turns the TXT files of TextResources.dll into ordinary resource DLLs, for the finished mod.
#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "../src/files.h"
#include "../src/text_file.h"

namespace
{
constexpr WORD kTypeString = 6;
constexpr WORD kTypeHtml = 23;
constexpr uint32_t kNamesPerBlock = 16;
constexpr WORD kEnglishUs = 0x0409;

const char kHelp[] =
    "TextPacker - turns TextResources TXT files into ordinary resource DLLs\n\n"
    "  TextPacker.exe                    in the EXE folder: packs all texts into the DLLs they belong to\n"
    "  TextPacker.exe <folder>           the same for another folder that contains freelancer.ini\n"
    "  TextPacker.exe texts.txt          creates a new DLL\n"
    "  TextPacker.exe texts.txt my.dll   adds the texts to a copy of my.dll\n\n"
    "  --replace   allows replacing texts that my.dll already contains\n\n"
    "The result is always written to a new folder \"packed\", no existing DLL is changed.\n";

struct Error : std::runtime_error { using runtime_error::runtime_error; };

int g_problems = 0;

void Problem(const std::string& message)
{
    std::printf("PROBLEM: %s\n", message.c_str());
    ++g_problems;
}

std::wstring Widen(const std::string& s)
{
    std::wstring out(s.size(), L'\0');
    out.resize(MultiByteToWideChar(CP_ACP, 0, s.data(), static_cast<int>(s.size()), &out[0], static_cast<int>(out.size())));
    return out;
}

std::wstring WithoutExtension(const std::wstring& path) { return path.substr(0, path.find_last_of(L'.')); }
bool Exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }
bool IsFolder(const std::wstring& path) { return Exists(path) && GetFileAttributesW(path.c_str()) & FILE_ATTRIBUTE_DIRECTORY; }
bool HasExtension(const std::wstring& path, const wchar_t* extension)
{
    return path.size() > 4 && lstrcmpiW(path.c_str() + path.size() - 4, extension) == 0;
}

std::wstring FullPath(const std::wstring& path)
{
    wchar_t full[MAX_PATH] = {};
    const DWORD length = GetFullPathNameW(path.c_str(), MAX_PATH, full, nullptr);
    if (!length || length >= MAX_PATH) throw Error("Invalid path: " + Narrow(path));
    return full;
}

std::string Read(const std::wstring& path)
{
    std::string bytes;
    if (!ReadWholeFile(path, bytes)) throw Error("Cannot read " + Narrow(path));
    return bytes;
}

// TextResources.dll itself, under any name. It holds no texts, so an ordinary DLL takes its place.
bool IsLoader(const std::string& dll) { return dll.find("Free IDs for new texts: ") != dll.npos; }

std::string EmptyDll()
{
    const HRSRC found = FindResourceW(nullptr, MAKEINTRESOURCEW(1), MAKEINTRESOURCEW(10));
    return {static_cast<const char*>(LockResource(LoadResource(nullptr, found))), SizeofResource(nullptr, found)};
}

BOOL CALLBACK CollectLanguage(HMODULE, LPCWSTR, LPCWSTR, WORD language, LONG_PTR out)
{
    reinterpret_cast<std::set<WORD>*>(out)->insert(language);
    return TRUE;
}

BOOL CALLBACK FirstName(HMODULE, LPCWSTR, LPWSTR id, LONG_PTR out)
{
    if (!IS_INTRESOURCE(id)) return TRUE;
    *reinterpret_cast<WORD*>(out) = LOWORD(reinterpret_cast<ULONG_PTR>(id));
    return FALSE;
}

// The texts of a DLL file.
class ResourceDll
{
public:
    explicit ResourceDll(const std::wstring& path) : module_(LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE))
    {
        if (!module_) throw Error("Not a valid DLL: " + Narrow(path));
    }
    ~ResourceDll() { FreeLibrary(module_); }
    ResourceDll(const ResourceDll&) = delete;
    ResourceDll& operator=(const ResourceDll&) = delete;

    std::set<WORD> Languages(WORD type, WORD name) const
    {
        std::set<WORD> languages;
        EnumResourceLanguagesW(module_, MAKEINTRESOURCEW(type), MAKEINTRESOURCEW(name),
                               &CollectLanguage, reinterpret_cast<LONG_PTR>(&languages));
        return languages;
    }

    // The language of the texts already in the DLL
    WORD MainLanguage() const
    {
        for (const WORD type : {kTypeString, kTypeHtml})
        {
            WORD name = 0;
            EnumResourceNamesW(module_, MAKEINTRESOURCEW(type), &FirstName, reinterpret_cast<LONG_PTR>(&name));
            const auto languages = Languages(type, name);
            if (!languages.empty()) return *languages.begin();
        }
        return kEnglishUs;
    }

    std::optional<std::u16string> Get(WORD type, WORD name, WORD language) const
    {
        const HRSRC found = FindResourceExW(module_, MAKEINTRESOURCEW(type), MAKEINTRESOURCEW(name), language);
        if (!found) return std::nullopt;
        const auto* data = static_cast<const char16_t*>(LockResource(LoadResource(module_, found)));
        return std::u16string(data, SizeofResource(module_, found) / sizeof(char16_t));
    }

private:
    HMODULE module_;
};

std::vector<std::u16string> SplitBlock(const std::u16string& block)
{
    std::vector<std::u16string> names(kNamesPerBlock);
    size_t pos = 0;
    for (auto& name : names)
    {
        if (pos >= block.size()) break;
        name = block.substr(pos + 1, block[pos]);
        pos += 1 + block[pos];
    }
    return names;
}

struct Resource { WORD type, name, language; std::u16string data; };
using TextMap = std::map<uint32_t, std::u16string>;

WORD BlockOf(uint32_t id) { return static_cast<WORD>((id & 0xFFFF) / kNamesPerBlock + 1); }

// A string resource always holds 16 names, so new ones are merged with their neighbours.
void AddNames(const TextMap& names, const ResourceDll& dll, WORD newLanguage, std::vector<Resource>& out)
{
    for (auto it = names.begin(); it != names.end();)
    {
        const WORD block = BlockOf(it->first);
        const auto end = std::find_if(it, names.end(), [&](const auto& entry) { return BlockOf(entry.first) != block; });
        auto languages = dll.Languages(kTypeString, block);
        if (languages.empty()) languages.insert(newLanguage);
        for (const WORD language : languages)
        {
            auto merged = SplitBlock(dll.Get(kTypeString, block, language).value_or(u""));
            for (auto name = it; name != end; ++name) merged[name->first % kNamesPerBlock] = name->second;
            std::u16string data;
            for (const auto& name : merged) (data += static_cast<char16_t>(name.size())) += name;
            out.push_back({kTypeString, block, language, data});
        }
        it = end;
    }
}

void AddInfocards(const TextMap& infocards, const ResourceDll& dll, WORD newLanguage, std::vector<Resource>& out)
{
    for (const auto& [id, text] : infocards)
    {
        const WORD name = LOWORD(id);
        if (!name)
        {
            Problem("infocard " + std::to_string(id) + " skipped, a DLL cannot contain this number. Use the next one");
            continue;
        }
        auto languages = dll.Languages(kTypeHtml, name);
        if (languages.empty()) languages.insert(newLanguage);
        for (const WORD language : languages) out.push_back({kTypeHtml, name, language, text});
    }
}

std::string Count(const Texts& texts)
{
    return std::to_string(texts.names.size()) + " names, " + std::to_string(texts.infocards.size()) + " infocards";
}

// Writes a copy of dllBytes with the texts to target. Only the lower 16 bits of the IDs count here.
void Pack(const std::string& dllBytes, const Texts& texts, const std::wstring& target)
{
    CreateDirectoryW(Folder(target).c_str(), nullptr);
    if (!WriteWholeFile(target, dllBytes)) throw Error("Cannot write " + Narrow(target));

    std::vector<Resource> resources;
    {
        const ResourceDll dll(target);
        const WORD language = dll.MainLanguage();
        AddNames(texts.names, dll, language, resources);
        AddInfocards(texts.infocards, dll, language, resources);
    }

    bool ok = false;
    if (const HANDLE update = BeginUpdateResourceW(target.c_str(), FALSE))
    {
        ok = true;
        for (Resource& r : resources)
            ok = ok && UpdateResourceW(update, MAKEINTRESOURCEW(r.type), MAKEINTRESOURCEW(r.name), r.language, &r.data[0],
                                       static_cast<DWORD>(r.data.size() * sizeof(char16_t)));
        ok = EndUpdateResourceW(update, !ok) && ok;
    }
    if (ok)
    {
        const ResourceDll result(target);
        ok = std::all_of(resources.begin(), resources.end(), [&](const Resource& r) { return result.Get(r.type, r.name, r.language) == r.data; });
    }
    if (!ok)
    {
        DeleteFileW(target.c_str());
        throw Error("Writing the texts to " + Narrow(target) + " failed. Is another program using the file?");
    }
    std::printf("  packed\\%s: %s\n", Narrow(FileName(target)).c_str(), Count(texts).c_str());
}

template <typename Fn>
void ForEachId(const Texts& texts, Fn fn)
{
    for (const auto& entry : texts.names) fn(entry.first);
    for (const auto& entry : texts.infocards) fn(entry.first);
}

void ReportTextProblems(const Texts& texts)
{
    for (const auto& problem : texts.problems) Problem(problem);
}

// Everything the game shows with the loader, moved into the DLLs the numbers belong to. No number changes.
void PackGame(const std::wstring& folder)
{
    std::vector<std::string> dlls = ParseResourceDlls(Read(folder + L"freelancer.ini"));
    dlls.insert(dlls.begin(), "resources.dll");

    // A DLL that is listed twice is loaded once, so only its first number range counts.
    std::vector<std::wstring> sources;
    std::set<uint32_t> repeated;
    for (uint32_t slot = 0; slot < dlls.size(); ++slot)
    {
        const std::wstring source = FullPath(folder + Widen(dlls[slot]));
        const auto same = [&](const std::wstring& other) { return lstrcmpiW(other.c_str(), source.c_str()) == 0; };
        if (std::any_of(sources.begin(), sources.end(), same))
        {
            Problem(dlls[slot] + " is listed twice in [Resources] of freelancer.ini, remove the second line");
            repeated.insert(slot);
        }
        sources.push_back(source);
    }

    Texts texts;
    bool found = false;
    for (uint32_t slot = 0; slot < dlls.size(); ++slot)
    {
        const std::wstring& path = sources[slot];
        std::string bytes;
        if (repeated.count(slot) || !ReadWholeFile(path, bytes) || !IsLoader(bytes)) continue;
        for (const auto& txtPath : TextFiles(WithoutExtension(path)))
        {
            if (!Exists(txtPath)) continue;
            std::printf("Read %s\n", Narrow(txtPath).c_str());
            ParseTextFile(Read(txtPath), Narrow(FileName(txtPath)), texts);
            found = true;
        }
    }
    if (!found) throw Error("[Resources] of freelancer.ini lists no TextResources.dll that has a TXT file");
    ReportTextProblems(texts);

    std::map<uint32_t, Texts> bySlot;
    for (const auto& [id, text] : texts.names) bySlot[id >> 16].names[id] = text;
    for (const auto& [id, text] : texts.infocards) bySlot[id >> 16].infocards[id] = text;
    if (bySlot.empty()) throw Error("The TXT file contains no texts");

    // DLLs from the last run could contain texts that are no longer in the TXT files.
    for (const auto& source : sources) DeleteFileW((folder + L"packed\\" + FileName(source)).c_str());

    std::printf("\nWritten to %s:\n", Narrow(folder).c_str());
    for (const auto& [slot, part] : bySlot)
    {
        if (slot >= dlls.size() || repeated.count(slot))
        {
            ForEachId(part, [](uint32_t id) { Problem("ID " + std::to_string(id) + " belongs to no DLL in [Resources], it was skipped"); });
            continue;
        }
        const std::string bytes = Read(sources[slot]);
        Pack(IsLoader(bytes) ? EmptyDll() : bytes, part, folder + L"packed\\" + FileName(sources[slot]));
    }

    // A loader without texts of its own still needs its place, otherwise the numbers of the DLLs after it change.
    for (uint32_t slot = 1; slot < dlls.size(); ++slot)
    {
        std::string bytes;
        if (!bySlot.count(slot) && !repeated.count(slot) && ReadWholeFile(sources[slot], bytes) && IsLoader(bytes))
            Pack(EmptyDll(), {}, folder + L"packed\\" + FileName(sources[slot]));
    }
    std::printf("\nTo use them, copy the DLLs to the EXE folder of your mod and leave out the TXT files.\n"
                "freelancer.ini and all numbers stay as they are.\n");
}

// The position of a DLL in [Resources], if there is a freelancer.ini next to it
std::optional<uint32_t> FindSlot(const std::wstring& dllPath)
{
    std::string ini;
    if (!ReadWholeFile(Folder(dllPath) + L"freelancer.ini", ini)) return std::nullopt;
    if (lstrcmpiW(FileName(dllPath).c_str(), L"resources.dll") == 0) return 0;
    const auto dlls = ParseResourceDlls(ini);
    for (uint32_t i = 0; i < dlls.size(); ++i)
        if (lstrcmpiW(FullPath(Folder(dllPath) + Widen(dlls[i])).c_str(), dllPath.c_str()) == 0) return i + 1;
    return std::nullopt;
}

void PackFiles(const std::vector<std::wstring>& txtPaths, const std::wstring& dllPath, bool replace)
{
    Texts texts;
    for (const auto& path : txtPaths) ParseTextFile(Read(path), Narrow(FileName(path)), texts);
    ReportTextProblems(texts);

    std::set<uint32_t> slots;
    ForEachId(texts, [&](uint32_t id) { slots.insert(id >> 16); });
    if (slots.empty()) throw Error("The TXT file contains no texts");
    if (slots.size() > 1)
        throw Error("The numbers in the TXT file belong to several DLLs. Start TextPacker.exe without files in the EXE folder, it then sorts them");
    const uint32_t oldSlot = *slots.begin();
    const std::wstring packed = Folder(txtPaths.front()) + L"packed\\";

    if (dllPath.empty())
    {
        std::printf("Written to %s:\n", Narrow(Folder(txtPaths.front())).c_str());
        Pack(EmptyDll(), texts, packed + WithoutExtension(FileName(txtPaths.front())) + L".dll");
        if (oldSlot) std::printf("\nYour numbers fit if this is DLL line %u in [Resources] of freelancer.ini.\n", oldSlot);
        else std::printf("\nNumber in the game = 65536 x (number of the DLL line in [Resources]) + number in the TXT file.\n");
        return;
    }

    const std::string bytes = Read(dllPath);
    const bool isLoader = IsLoader(bytes);
    const auto newSlot = FindSlot(dllPath);
    if (!isLoader && !replace && newSlot != oldSlot)
    {
        // The numbers were not made for this DLL, so replacing something would be an accident.
        const ResourceDll dll(dllPath);
        const WORD language = dll.MainLanguage();
        std::string taken;
        const auto add = [&](uint32_t id) { taken += (taken.empty() ? "" : ", ") + std::to_string(id); };
        for (const auto& [id, text] : texts.names)
            if (!SplitBlock(dll.Get(kTypeString, BlockOf(id), language).value_or(u""))[id % kNamesPerBlock].empty()) add(id);
        for (const auto& [id, text] : texts.infocards)
            if (dll.Get(kTypeHtml, LOWORD(id), language)) add(id);
        if (!taken.empty())
            throw Error(Narrow(FileName(dllPath)) + " already contains other texts for these numbers: " + taken +
                        "\nUse other numbers, or --replace to replace those texts. Nothing was written");
    }

    std::printf("Written to %s:\n", Narrow(Folder(txtPaths.front())).c_str());
    Pack(isLoader ? EmptyDll() : bytes, texts, packed + FileName(dllPath));
    if (!newSlot)
        std::printf("\nNumber in the game = 65536 x (number of the DLL line in [Resources]) + (number in the TXT file modulo 65536).\n");
    else if (*newSlot != oldSlot)
        std::printf("\nATTENTION, the numbers change: %s %u %s every number from the TXT file in your INI files.\n",
                    *newSlot > oldSlot ? "add" : "subtract", (*newSlot > oldSlot ? *newSlot - oldSlot : oldSlot - *newSlot) << 16,
                    *newSlot > oldSlot ? "to" : "from");
    else
        std::printf("\nAll numbers stay as they are.\n");
}

int Run(int argc, wchar_t** argv)
{
    std::vector<std::wstring> txtPaths;
    std::wstring dllPath, folder;
    bool replace = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::wstring arg = argv[i];
        if (arg == L"--replace") { replace = true; continue; }
        if (arg == L"--help" || arg == L"-h" || arg == L"/?") { std::fputs(kHelp, stdout); return 0; }
        const std::wstring path = FullPath(arg);
        if (IsFolder(path)) folder = path.back() == L'\\' ? path : path + L"\\";
        else if (lstrcmpiW(FileName(path).c_str(), L"freelancer.ini") == 0) folder = Folder(path);
        else if (HasExtension(path, L".txt")) txtPaths.push_back(path);
        else if (HasExtension(path, L".dll") && dllPath.empty()) dllPath = path;
        else throw Error("Unexpected argument: " + Narrow(arg) + "\n\n" + kHelp);
    }

    if (!txtPaths.empty() && folder.empty()) PackFiles(txtPaths, dllPath, replace);
    else if (!txtPaths.empty() || !dllPath.empty()) throw Error(std::string("This combination is not possible.\n\n") + kHelp);
    else
    {
        if (folder.empty())
        {
            wchar_t self[MAX_PATH] = {};
            GetModuleFileNameW(nullptr, self, MAX_PATH);
            folder = Folder(self);
        }
        if (!Exists(folder + L"freelancer.ini")) throw Error("No freelancer.ini in " + Narrow(folder) + "\n\n" + kHelp);
        PackGame(folder);
    }
    if (g_problems) std::printf("\n%d problem(s), see above.\n", g_problems);
    return g_problems ? 1 : 0;
}
} // namespace

int wmain(int argc, wchar_t** argv)
{
    SetConsoleOutputCP(CP_UTF8);
    int result = 2;
    try { result = Run(argc, argv); }
    catch (const Error& e) { std::printf("ERROR: %s\n", e.what()); }

    // Started by double-click or drag and drop: keep the window open.
    DWORD processes[2];
    if (GetConsoleProcessList(processes, 2) == 1)
    {
        std::printf("\nPress Enter to close.");
        std::getchar();
    }
    return result;
}
