// Reads TextResources.txt. Free of Windows headers so it can be tested natively.
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

struct Texts
{
    std::map<uint32_t, std::u16string> names;     // ids_name: string table entries
    std::map<uint32_t, std::u16string> infocards; // ids_info: complete RDL documents, with BOM
    std::vector<std::string> problems;            // "file:line: message"
};

// Adds the contents of one file. Later entries win over earlier ones with the same ID.
void ParseTextFile(std::string_view bytes, const std::string& fileName, Texts& out);

// UTF-16 (BOM), UTF-8 (with or without BOM), otherwise Windows-1252.
std::u16string DecodeText(std::string_view bytes);

// Turns the body of an [infocard] section into the XML the game expects.
std::u16string BuildInfocard(std::u16string_view body);

// The DLL lines of [Resources] in freelancer.ini, in order. The first one is ID slot 1.
std::vector<std::string> ParseResourceDlls(std::string_view ini);
