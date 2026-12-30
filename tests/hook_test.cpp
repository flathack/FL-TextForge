// Stands in for Freelancer.exe: loads the [Resources] DLLs and looks texts up the way the game does.
// Runs once with the TXT files and once with the DLLs that TextPacker.exe made from them, which must show the same.
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::printf("%s:%d: %s\n", __FILE__, __LINE__, #x); std::exit(1); } } while (0)

static std::vector<HMODULE> g_modules;

static std::wstring Name(unsigned id)
{
    const HMODULE module = g_modules[id >> 16];
    id &= 0xFFFF;
    const HRSRC found = FindResourceExA(module, MAKEINTRESOURCEA(6), MAKEINTRESOURCEA((id >> 4) + 1), 0);
    if (!found) return L"(none)";
    auto* p = static_cast<const wchar_t*>(LockResource(LoadResource(module, found)));
    for (unsigned i = id & 15; i; --i) p += *p + 1;
    return std::wstring(p + 1, *p);
}

static std::wstring Infocard(unsigned id)
{
    const HMODULE module = g_modules[id >> 16];
    const HRSRC found = FindResourceExA(module, MAKEINTRESOURCEA(23), MAKEINTRESOURCEA(id & 0xFFFF), 0);
    if (!found) return L"(none)";
    auto* p = static_cast<const wchar_t*>(LockResource(LoadResource(module, found)));
    CHECK(*p == 0xFEFF);
    return std::wstring(p + 1, SizeofResource(module, found) / 2 - 1);
}

int main(int argc, char**)
{
    for (const char* dll : {"resources.dll", "TextResources.dll", "original.dll", "OtherMod.dll"})
    {
        g_modules.push_back(LoadLibraryA(dll));
        CHECK(g_modules.back());
    }

    // Own texts; the unused names of the same block are empty
    CHECK(Name(65537) == L"New ä");
    CHECK(Name(65538).empty());
    CHECK(Name(131071) == L"last");
    CHECK(Name(65600) == L"(none)");
    CHECK(Infocard(65540).find(L"<TEXT>Card</TEXT>") != std::wstring::npos);

    // Replaced and untouched texts of an ordinary resource DLL
    CHECK(Name(131073) == L"replaced");
    CHECK(Name(131074) == L"two");
    CHECK(Name(131104) == L"far");
    CHECK(Infocard(131077).find(L"new card") != std::wstring::npos);
    CHECK(Infocard(131078) == L"<RDL/>");
    CHECK(Infocard(131079) == L"(none)");
    CHECK(Name(1) == L"ui");

    // A renamed second copy has its own file and slot, and both can change the same block
    CHECK(Name(196609) == L"other mod");
    CHECK(Name(131075) == L"by other");

    if (argc > 1)
    {
        std::puts("hook_test with packed DLLs: OK");
        return 0;
    }

    // Unloading restores the imports
    FreeLibrary(g_modules[3]);
    FreeLibrary(g_modules[1]);
    CHECK(Name(131073) == L"one");
    std::puts("hook_test: OK");
}
