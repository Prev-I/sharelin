#ifndef UPDATESWATCH_H
#define UPDATESWATCH_H

#include <time.h>
#include <string>
#include "thread.h"
#include "httptransfer.h"
#include "dnsresolver.h"
#include "period.h"
 
class UpdatesWatch: private HttpTransfer
{
	public:
		UpdatesWatch();
		void Tic();
		bool GetNewVersion(std::string& version, std::string& link, std::string& comments);
		~UpdatesWatch();

	protected:
		void OnClose(int err);
		void OnMessageHeader(const std::string& firstLine, const HttpHeaders& headers);
		void OnData(const char* buf, unsigned int len);
		void OnConnect();

	private:
		std::string filePart_;
		std::string updatesFile_;
		Mutex mx_;
		Period periodUpdates_;
		bool active_;
};

#endif //UPDATESWATCH_H 
