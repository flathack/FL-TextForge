// File helpers shared by TextResources.dll and TextPacker.exe.
#pragma once

#include <string>
#include <vector>

bool ReadWholeFile(const std::wstring& path, std::string& out);
bool WriteWholeFile(const std::wstring& path, const std::string& bytes);

std::string Narrow(const std::wstring& s); // UTF-8
std::wstring FileName(const std::wstring& path);
std::wstring Folder(const std::wstring& path); // with the backslash at the end

// The texts of a DLL, basePath being its path without ".dll": <basePath>.txt, then <basePath>\*.txt in alphabetical order.
std::vector<std::wstring> TextFiles(const std::wstring& basePath);
