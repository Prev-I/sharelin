#ifndef HTTP_HPP
#define HTTP_HPP

#include <map>
#include <string>

namespace http
{

typedef std::map<std::string, std::string> Headers;

struct MessageHeader
{
	bool FromString(const std::string& str);
	std::string firstLine;
	Headers headers;
};

}

#endif //HTTP_HPP





