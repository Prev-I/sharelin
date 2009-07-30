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

#ifndef STATISTICS_H
#define STATISTICS_H

#include "types.h"
#include "thread.h"
#include <string>
#include <list>
#include <map>
#include "period.h"

struct Statistics
{
	struct UploadedFile
	{
		std::string nick;
		std::string file;
		uint64 bytesSent;
		uint32 ip;
	};
	typedef std::list<UploadedFile> UploadedFilesList;

	Statistics():
		nowUploaded(0), totalUploaded(0), totalUploadedFiles(0),
		nowDownloaded(0), totalDownloaded(0), totalDownloadedFiles(0),
		maxUptime(0), 
		timeStart(0) 
	{}

	time_t Uptime();
	typedef std::map<std::string, uint64> RecentlyDownloadedContainer;
	uint64 nowUploaded;
	uint64 totalUploaded; 
	uint64 totalUploadedFiles;
	uint64 nowDownloaded;
	uint64 totalDownloaded;
	uint64 totalDownloadedFiles;
	time_t maxUptime;
	time_t timeStart;
	RecentlyDownloadedContainer recentlyDownloaded;
	UploadedFilesList recentlyUploaded;
};

class StatisticsManager 
{
public:
	StatisticsManager();
	void AddUploaded(uint64 n);
	void AddUploaded(const std::string& file, const std::string& nick, uint64 bytesSent, uint32 ip);
	void AddDownloaded(uint64 n);
	void AddDownloaded(const std::string& file, uint64 size);
	void EraseDownloaded(const std::string& file);
	void EnableStoring(const std::string& file);
	void Tic();
	void Save();
	Statistics GetStatistics();
	
private:

	Mutex mx_;
	std::string storing_;
	Period periodSave_;
	Statistics statistics_;
};

#endif //STATISTICS_H

