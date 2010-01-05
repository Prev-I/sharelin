#ifndef HTTPTRANSFER_H
#define HTTPTRANFER_H

#include "asyncsocket.h"
#include <vector>
#include <map>
#include <string>

typedef std::map<std::string, std::string> HttpHeaders;

class HttpTransfer: protected AsyncSocket
{
	public:
		HttpTransfer(): length_(0), offset_(0) {};

	protected:
		virtual void OnMessageHeader(const std::string& firstLine, const HttpHeaders& headers) = 0;
		void SendMessageHeader(const std::string& firstLine, const HttpHeaders& headers);
		virtual void OnData(const char* data, unsigned int len) = 0;

	private:
		typedef std::vector<char> Buffer;

		void OnReceive();
		bool ProcessMessageHeader();

		unsigned int length_;
		unsigned int offset_;
		Buffer buffer_;
};

#endif //HTTPTRANSFER_H





