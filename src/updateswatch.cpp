#include "updateswatch.h"
#include "identity.hpp"
#include <stdio.h>
#include <sstream>
#include "verbose.h"
#include "debug.h"

extern Verbose verb;

UpdatesWatch::UpdatesWatch():
	active_(false)
{
	periodUpdates_.SetHours(24);
}

UpdatesWatch::~UpdatesWatch()
{
	if(!IsClosed())
		Close();
}

void UpdatesWatch::Tic()
{
	if(!active_ && periodUpdates_.Set())
	{
		verb.adv << "Checking for new version" << verb.flush;
		active_ = true;
		filePart_.clear();
		Connect("sharelin.sourceforge.net", 80);
	}
}	

void UpdatesWatch::OnClose(int err)
{
	mx_.Lock();
	updatesFile_ = filePart_;
	active_ = false;
	mx_.Unlock();
	std::string version, link, comments;
	if(GetNewVersion(version, link, comments))
		verb.bas << "New Sharelin version is available: " << version << verb.flush;
}

void UpdatesWatch::OnData(const char* data, unsigned int len)
{
	MLock lock(mx_);
	filePart_.append(data, len);
}

void UpdatesWatch::OnConnect()
{
	verb.dev << "Connected to sharelin web site, sending headers." << verb.flush;
	const std::string firstLine = "GET /version.dat HTTP/1.0";
	
	HttpHeaders headers;
	headers["User-Agent"] = MY_FULL_NAME;
	headers["Accept"] = "*/*";
	headers["Host"] = "sharelin.sourceforge.net";
	headers["Connection"] = "close";

	SendMessageHeader(firstLine, headers);
}

void UpdatesWatch::OnMessageHeader(const std::string& firstLine, const HttpHeaders& headers)
{
	std::stringstream sLine(firstLine);
	std::string proto;
	uint code;
	if((sLine >> proto >> code) && code == 200)
		return;
	else
	{
		Close();
		active_ = false;
	}
}

bool UpdatesWatch::GetNewVersion(std::string& version, std::string& link, std::string& comments)
{
	MLock lock(mx_);
	std::stringstream sFile(updatesFile_);
	uint vdate;
	std::string tmpVersion;
	if(sFile >> vdate >> tmpVersion)
	{
		if(vdate > MY_BIRTHDAY)
		{
			version = tmpVersion;
			sFile>>link;
			sFile.ignore(1, '\n');
			std::string line;
			while(std::getline(sFile, line))
					comments += line + "\n";
			return true;
		}
	}
	return false;
}

