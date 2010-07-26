#ifndef HTTPTRANSFER_H
#define HTTPTRANFER_H

#include "asyncsocket.h"
#include <vector>
#include <map>
#include <string>
#include "dnsresolver.h"

typedef std::map<std::string, std::string> HttpHeaders;

class HttpTransfer: protected AsyncSocket, private DnsClient
{
	public:
		HttpTransfer(): length_(0), offset_(0) {};
		void Connect(uint32 ip, uint16 port);
		void Connect(const std::string& name, uint16 port);

	protected:
		virtual void OnMessageHeader(const std::string& firstLine, const HttpHeaders& headers) = 0;
		void SendMessageHeader(const std::string& firstLine, const HttpHeaders& headers);
		virtual void OnData(const char* data, unsigned int len) = 0;
		virtual void OnResolved(uint32 ip);

	private:
		typedef std::vector<char> Buffer;

		void OnReceive();
		bool ProcessMessageHeader();

		unsigned int length_;
		unsigned int offset_;
		Buffer buffer_;
		uint16 port_;
};

#endif //HTTPTRANSFER_H





