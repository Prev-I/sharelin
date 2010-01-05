#ifndef URL_HPP
#define URL_HPP

#include <string>

struct URL
{
	void Clear();
	std::string Format() const;
	std::string FormatQuery() const;
	bool FromString(std::string str);

	std::string proto;
	std::string host;
	std::string uri;
	std::string query;
	unsigned int port;
};

std::string EncodeURL(const std::string& str);
std::string DecodeURL(const std::string& str);

#endif //URL_HPP


