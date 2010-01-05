#include "http.hpp"
#include <sstream>
#include <algorithm>

typedef unsigned int uint;

namespace http
{

bool AddHeader(const char* s, unsigned int len, Headers& headers)
{
	unsigned int i = 0;

	while(i < len && s[i] != ':')
		++i;

	const unsigned int sep = i++;

	while(i < len && s[i] == ' ')
		++i;

	if(i == 1 || i == len)
		return false;

	assert(sep > 0 && i < len); 

	std::string header(s, sep);
	std::transform(header.begin(), header.end(), header.begin(), ::tolower);
	headers[header] = std::string(s + i, len - i);

	return true;
}

bool FromRawString(const char* s, unsigned int len, std::string& startingLine, Headers& headers)
{
	unsigned int i = 0, last = 0;

	do
	{
		if(i == len || s[i] == '\r' || s[i] == '\n')
		{
			if(i > last)
			{
				const unsigned int sl = i - last;

				if(last == 0)
					startingLine = std::string(s, sl);
				else
					AddHeader(s + last, sl, headers);
			}
			else
				return false;

			while(i < len && (s[i] == '\r' || s[i] == '\n'))
				++i;

			last = i;
		}
		else
			++i;
	} 
	while(i < len);

	return true;
}

bool MessageHeader::FromString(const std::string& str)
{
	return FromRawString(str.c_str(), str.size(), firstLine, headers);
}

}//http
