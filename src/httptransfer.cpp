#include "httptransfer.h"
#include <sstream>
#include <cstddef>
#include "debug.h"
#include "misc.h"
#include <algorithm>

extern DnsResolver dns_resolver;

typedef unsigned int uint;

namespace
{
bool AddHeader(const char* s, unsigned int len, HttpHeaders& headers)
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

bool FromRawString(const char* s, unsigned int len, std::string& startingLine, HttpHeaders& headers)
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
}

void HttpTransfer::SendMessageHeader(const std::string& firstLine, const HttpHeaders& headers)
{
	std::stringstream s;
	s << firstLine << "\r\n";
	for(HttpHeaders::const_iterator i = headers.begin(); i != headers.end(); ++i)
		s << i->first << ": " << i->second << "\r\n";
	s << "\r\n";
	SendString(s.str());
}

bool HttpTransfer::ProcessMessageHeader()
{
	std::string startingLine;
	HttpHeaders headers;
	bool result = FromRawString(&buffer_[0], buffer_.size(), startingLine, headers);
	buffer_.clear();
	if(result)
	{
		offset_ = length_ = 0;
		HttpHeaders::iterator i = headers.find("content-length");
		if(i != headers.end())
			length_ = atoi(i->second.c_str());
		OnMessageHeader(startingLine, headers);
	}
	return result;
}

void HttpTransfer::OnReceive()
{
	const std::size_t bufSize = 1024;
	char buf[bufSize];
	int n = Receive(buf, bufSize);

	if(n > 0)
	{
		uint dataOffset = 0;

		if(length_ == 0)
		{
			buffer_.reserve(buffer_.size() + n);
			for(char* c = buf; c != buf + n; ++c)
			{
				buffer_.push_back(*c);
				++dataOffset;
				const std::size_t sz = buffer_.size();
				if(sz >= 4 && buffer_[sz - 4] == '\r' && buffer_[sz - 3] == '\n' && buffer_[sz - 2] == '\r' && buffer_[sz - 1] == '\n')
				{
					if(ProcessMessageHeader())
					{
						if(IsClosed()) return;
						else break;
					}
					else
					{
						Close();
						OnClose(0);
						return;
					}
				}
			}
		}

		n -= dataOffset;

		if(length_ > 0 && n > 0)
		{
			if(offset_ + n <= length_)
			{
				offset_ += n;
				OnData(buf + dataOffset, n);
				if(offset_ == length_)
					offset_ = length_ = 0;

			}
			else
			{
				Close();
				OnClose(0);
			}
		}
	}
	else
	{
		Close();
		OnClose(0);
	}
}

void HttpTransfer::Connect(uint32 ip, uint16 port)
{
	port_ = port;
	AsyncSocket::Connect(ip, port);
}

void HttpTransfer::Connect(const std::string& name, uint16 port)
{
	port_ = port;
	dns_resolver.Resolve(name, this);
}

void HttpTransfer::OnResolved(uint32 ip)
{
	if(ip == INADDR_NONE)
		OnClose(0);
	else
		Connect(ip, port_);
}
