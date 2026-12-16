#include "String.h"
#include <cwctype>

// wchar_t, not unsigned char: a narrowing lambda turned e.g. U+0120 into 0x20 (a space)
static bool IsNotSpace(wchar_t ch)
{
	return !std::iswspace(ch);
}

// trim from start
std::wstring ltrim(std::wstring s) {
	s.erase(s.begin(),std::find_if(s.begin(),s.end(),IsNotSpace));
	return s;
}

// trim from end
std::wstring rtrim(std::wstring s) {
	s.erase(std::find_if(s.rbegin(),s.rend(),IsNotSpace).base(),s.end());
	return s;
}

// trim from both ends
std::wstring trim(std::wstring s) {
	return ltrim(rtrim(s));
}

std::vector<std::wstring> split(std::wstring str,wchar_t* delim)
{
	std::vector<std::wstring> strings;
	size_t start;
	size_t end = 0;
	while((start = str.find_first_not_of(delim,end)) != std::wstring::npos) {
		end = str.find(delim,start);
		strings.push_back(trim(str.substr(start,end - start)));
	}
	return strings;
}

int TrailingNumber(const std::wstring& s)
{
	size_t last = s.find_last_not_of(L"0123456789");
	size_t start = (last == std::wstring::npos) ? 0 : last + 1;
	if(start >= s.size())
		return 0;
	return _wtoi(s.c_str() + start);
}
