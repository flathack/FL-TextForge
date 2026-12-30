// Freelancer.exe and FLServer.exe look up every text the same way: the upper 16 bits of the ID
// select a DLL (0 = resources.dll, then [Resources] of freelancer.ini in order), the lower 16
// bits a resource in it, fetched with FindResourceExA -> SizeofResource -> LoadResource.
// Replacing these three imports of the host program is enough; no game address is needed.
#include "resource_hook.h"

#include <windows.h>

#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <set>

namespace
{
constexpr WORD kTypeString = 6;
constexpr WORD kTypeHtml = 23;
constexpr uint32_t kNamesPerBlock = 16;

using FindResourceExA_t = HRSRC(WINAPI*)(HMODULE, LPCSTR, LPCSTR, WORD);
using LoadResource_t = HGLOBAL(WINAPI*)(HMODULE, HRSRC);
using SizeofResource_t = DWORD(WINAPI*)(HMODULE, HRSRC);

FindResourceExA_t g_findResource = nullptr;
LoadResource_t g_loadResource = nullptr;
SizeofResource_t g_sizeofResource = nullptr;

struct Patch { void** slot; void* original; };
std::vector<Patch> g_patches;

Texts g_texts;
std::vector<std::string> g_resourceDlls;
std::map<HMODULE, std::optional<uint32_t>> g_slots;
std::map<uint32_t, std::unique_ptr<std::u16string>> g_blocks; // key: ID of the block's first name
std::set<const std::u16string*> g_ours;                       // everything we handed out as HRSRC

CRITICAL_SECTION g_lock;
struct Lock
{
    Lock() { EnterCriticalSection(&g_lock); }
    ~Lock() { LeaveCriticalSection(&g_lock); }
};

HRSRC HandOut(const std::u16string& data)
{
    g_ours.insert(&data);
    return reinterpret_cast<HRSRC>(const_cast<std::u16string*>(&data));
}

const std::u16string* AsOurs(HRSRC resource)
{
    const auto it = g_ours.find(reinterpret_cast<const std::u16string*>(resource));
    return it == g_ours.end() ? nullptr : *it;
}

// Resolved on first use: at load time the DLLs listed after ours do not exist yet.
std::optional<uint32_t> SlotOf(HMODULE module)
{
    if (!module) return std::nullopt;
    const auto [it, isNew] = g_slots.try_emplace(module);
    if (!isNew) return it->second;

    if (GetModuleHandleA("resources.dll") == module) it->second = 0;
    for (uint32_t i = 0; i < g_resourceDlls.size() && !it->second; ++i)
        if (GetModuleHandleA(g_resourceDlls[i].c_str()) == module) it->second = i + 1;
    return it->second;
}

// A string resource always holds 16 names, so ours are merged with the original neighbours.
const std::u16string* NameBlock(HMODULE module, LPCSTR blockName, WORD language, uint32_t firstId)
{
    const auto cached = g_blocks.find(firstId);
    if (cached != g_blocks.end()) return cached->second.get();

    const auto begin = g_texts.names.lower_bound(firstId);
    if (begin == g_texts.names.end() || begin->first - firstId >= kNamesPerBlock) return nullptr;

    const char16_t* original = nullptr;
    if (HRSRC found = g_findResource(module, MAKEINTRESOURCEA(kTypeString), blockName, language))
        original = static_cast<const char16_t*>(LockResource(g_loadResource(module, found)));

    auto block = std::make_unique<std::u16string>();
    for (uint32_t i = 0; i < kNamesPerBlock; ++i)
    {
        std::u16string_view text;
        if (original)
        {
            text = {original + 1, *original};
            original += 1 + *original;
        }
        const auto ours = g_texts.names.find(firstId + i);
        if (ours != g_texts.names.end()) text = ours->second;
        *block += static_cast<char16_t>(text.size());
        block->append(text);
    }
    return g_blocks.emplace(firstId, std::move(block)).first->second.get();
}

HRSRC WINAPI Hook_FindResourceExA(HMODULE module, LPCSTR type, LPCSTR name, WORD language)
{
    if (IS_INTRESOURCE(type) && IS_INTRESOURCE(name) && name)
    {
        const WORD typeId = LOWORD(reinterpret_cast<ULONG_PTR>(type));
        const uint32_t nameId = LOWORD(reinterpret_cast<ULONG_PTR>(name));
        if (typeId == kTypeHtml || typeId == kTypeString)
        {
            const Lock lock;
            if (const auto slot = SlotOf(module))
            {
                if (typeId == kTypeHtml)
                {
                    const auto card = g_texts.infocards.find(*slot << 16 | nameId);
                    if (card != g_texts.infocards.end()) return HandOut(card->second);
                }
                else if (nameId <= 0x10000 / kNamesPerBlock)
                {
                    const uint32_t firstId = (*slot << 16) + (nameId - 1) * kNamesPerBlock;
                    if (const auto* block = NameBlock(module, name, language, firstId)) return HandOut(*block);
                }
            }
        }
    }
    return g_findResource(module, type, name, language);
}

HGLOBAL WINAPI Hook_LoadResource(HMODULE module, HRSRC resource)
{
    {
        const Lock lock;
        // LockResource returns its argument unchanged, so the data pointer is a valid HGLOBAL here.
        if (const auto* ours = AsOurs(resource)) return const_cast<char16_t*>(ours->data());
    }
    return g_loadResource(module, resource);
}

DWORD WINAPI Hook_SizeofResource(HMODULE module, HRSRC resource)
{
    {
        const Lock lock;
        if (const auto* ours = AsOurs(resource)) return static_cast<DWORD>(ours->size() * sizeof(char16_t));
    }
    return g_sizeofResource(module, resource);
}

void** FindImport(const char* function)
{
    auto* base = reinterpret_cast<BYTE*>(GetModuleHandleA(nullptr));
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return nullptr;

    for (auto* dll = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); dll->Name; ++dll)
    {
        if (!dll->OriginalFirstThunk) continue;
        const auto* names = reinterpret_cast<const IMAGE_THUNK_DATA*>(base + dll->OriginalFirstThunk);
        auto* slots = reinterpret_cast<void**>(base + dll->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots)
        {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
            const auto* import = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData);
            if (std::strcmp(reinterpret_cast<const char*>(import->Name), function) == 0) return slots;
        }
    }
    return nullptr;
}

bool WriteSlot(void** slot, void* value)
{
    DWORD protection = 0;
    if (!VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &protection)) return false;
    *slot = value;
    VirtualProtect(slot, sizeof(*slot), protection, &protection);
    return true;
}

template <typename Fn>
bool Redirect(void** slot, Fn hook, Fn& original)
{
    original = reinterpret_cast<Fn>(*slot);
    if (!WriteSlot(slot, reinterpret_cast<void*>(hook))) return false;
    g_patches.push_back({slot, reinterpret_cast<void*>(original)});
    return true;
}
} // namespace

bool resource_hook::Install(Texts texts, std::vector<std::string> resourceDlls)
{
    void** find = FindImport("FindResourceExA");
    void** load = FindImport("LoadResource");
    void** size = FindImport("SizeofResource"); // FLServer does not import it
    if (!find || !load) return false;

    InitializeCriticalSection(&g_lock);
    g_texts = std::move(texts);
    g_resourceDlls = std::move(resourceDlls);

    // FindResourceExA last: the others must already understand the handles it returns.
    const bool ok = Redirect(load, &Hook_LoadResource, g_loadResource)
                 && (!size || Redirect(size, &Hook_SizeofResource, g_sizeofResource))
                 && Redirect(find, &Hook_FindResourceExA, g_findResource);
    if (!ok) Uninstall();
    return ok;
}

void resource_hook::Uninstall()
{
    for (const Patch& patch : g_patches) WriteSlot(patch.slot, patch.original);
    g_patches.clear();
}
