#pragma once
#include <algorithm> 
#include <cctype>
#include <locale>
#include <string>
#include <utility>
#include <vector>

std::wstring ltrim(std::wstring s);
std::wstring rtrim(std::wstring s);
std::wstring trim(std::wstring s);
std::vector<std::wstring> split(std::wstring str,wchar_t* delim);

// Replaces each $name$ whose name matches one of values (case-insensitive) with its
// value; every other '$' is kept as written.
std::wstring ReplaceDollarTokens(const std::wstring& text,const std::vector<std::pair<std::wstring,std::wstring>>& values);

// Number at the end of a string (\\.\DISPLAY12 -> 12), 0 if it doesn't end in a digit.
int TrailingNumber(const std::wstring& s);
