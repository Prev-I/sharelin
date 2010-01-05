/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <fstream>
#include "misc.h"
#include "verbose.h"
#include "settings.h"
#include <stdlib.h>
#include "statistics.h"
#include <sstream>
extern Verbose verbose;

StatisticsManager::StatisticsManager()
{
	statistics_.timeStart = time(0);
	periodSave_.SetMinutes(5);
}

void StatisticsManager::EnableStoring(const std::string& file)
{
	MLock lock(mx_);
	storing_ = file;
	std::ifstream f(storing_.c_str());
	std::string line;
	while(f >> line)
	{
		std::stringstream streamLine(line);
		std::string s;
		if(streamLine >> s)
		{
			if(ToLower(s) == "totaluploaded")	
			{
				streamLine >> statistics_.totalUploaded;	
				statistics_.totalUploaded *= 1024;
			}
			else if(ToLower(s) == "totaldownloaded")
			{
				streamLine >> statistics_.totalDownloaded;
				statistics_.totalDownloaded *= 1024;
			}
			else if(ToLower(s) == "maxuptime")
				streamLine >> statistics_.maxUptime;
		}
	}

}

void StatisticsManager::Save()
{
	MLock lock(mx_);
	if(storing_.empty())
		return;
	
	std::ofstream f(storing_.c_str());
	if(f.good())
	{
		f << "TotalUploaded " << statistics_.totalUploaded / 1024 << std::endl;
		f << "TotalDownloaded " << statistics_.totalDownloaded / 1024 << std::endl;
		f << "MaxUptime " << statistics_.maxUptime << std::endl;
		f << "LastUptime " << statistics_.Uptime() << std::endl;
		verb.adv << "Statistics saved" << verb.flush;
	}
	else
		verb.bas << "Can't save statistics" << verb.flush;
	
	f.close();
}

time_t Statistics::Uptime()
{
	return Since(timeStart);
}

void StatisticsManager::Tic()
{
	if(statistics_.Uptime() > statistics_.maxUptime)
		statistics_.maxUptime = statistics_.Uptime();

	if(periodSave_.Set())
		Save();
}

void StatisticsManager::AddUploaded(uint64 n)
{
	statistics_.nowUploaded += n;
	statistics_.totalUploaded += n;
}

void StatisticsManager::AddUploaded(const std::string& file, const std::string& nick, uint64 bytesSent, uint32 ip)
{
	if(bytesSent == 0)
		return;

	Statistics::UploadedFilesType::iterator i;
	MLock lock(mx_);
	for(i = statistics_.recentlyUploaded.begin(); i != statistics_.recentlyUploaded.end(); ++i)
		if(i->file == file && i->nick == nick && i->ip == ip)
			break;

	if(i != statistics_.recentlyUploaded.end())
		i->bytesSent += bytesSent;
	else
	{
		Statistics::UploadedFile f;
		f.file = file;
		f.nick = nick;
		f.bytesSent = bytesSent;
		f.ip = ip;
		statistics_.recentlyUploaded.push_front(f);
	}
}

void StatisticsManager::AddDownloaded(uint64 n)
{
	statistics_.nowDownloaded += n;
	statistics_.totalDownloaded += n;
}

void StatisticsManager::AddDownloaded(const std::string& file, uint64 size)
{
	MLock lock(mx_);
	statistics_.recentlyDownloaded[file] = size;
}

void StatisticsManager::EraseDownloaded(const std::string& file)
{
	MLock lock(mx_);
	statistics_.recentlyDownloaded.erase(file);
}

Statistics StatisticsManager::GetStatistics()
{
	MLock lock(mx_);
	return statistics_;
}

