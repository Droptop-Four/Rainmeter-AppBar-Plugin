#include "String.h"
#include <algorithm>
#include <cwchar>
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

std::vector<std::wstring> split(const std::wstring& str,wchar_t delim)
{
	std::vector<std::wstring> strings;
	size_t start;
	size_t end = 0;
	while((start = str.find_first_not_of(delim,end)) != std::wstring::npos) {
		end = str.find(delim,start);
		std::wstring item = trim(str.substr(start,end - start));
		if(!item.empty())
			strings.push_back(item);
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

std::wstring ReplaceDollarTokens(const std::wstring& text,const std::vector<std::pair<std::wstring,std::wstring>>& values)
{
	std::wstring ret;
	size_t pos = 0;
	while(pos < text.size())
	{
		size_t open = text.find(L'$',pos);
		if(open == std::wstring::npos)
		{
			ret.append(text,pos,std::wstring::npos);
			break;
		}
		ret.append(text,pos,open - pos);
		size_t close = text.find(L'$',open + 1);
		const std::wstring* value = nullptr;
		if(close != std::wstring::npos)
		{
			std::wstring name = text.substr(open + 1,close - open - 1);
			for(const auto& item : values)
				if(_wcsicmp(name.c_str(),item.first.c_str()) == 0)
				{
					value = &item.second;
					break;
				}
		}
		if(value)
		{
			ret.append(*value);
			pos = close + 1;
		} else
		{
			// not a known token: keep this '$', the next one may open a token
			ret.push_back(L'$');
			pos = open + 1;
		}
	}
	return ret;
}
