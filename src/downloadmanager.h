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
#ifndef DOWNLOADMANAGER_H
#define DOWNLOADMANAGER_H

#include "thread.h"
#include "types.h"
#include <vector>
#include "hashes.h"
#include "download.h"
#include "downloader.h"
#include "searchmanager.h"

//class SourceSearch;
class Link;

typedef std::map <std::string, int64> CompletedDownloads;

class DownloadManager {
	typedef std::map<uint, Download*> Downloads;
	Mutex mx;
	Mutex mx_recently;
	Downloads downloads;
	//Download* FindByHash(const Hash* p_hash);
	CompletedDownloads recently;
	//SourceSearch* p_search;
	
public:
	std::vector<DownloaderInfo> GetDownloadersInfo();
	std::vector<DownloadInfo> GetDownloadsInfo();
//	void OnSearchResults(uint id, const std::vector<SearchResult>& results);
	//uint CreateDownload(const Link& link);
	uint CreateDownload(DownloadRequest rq);
	void AddDownloadName(uint id, const std::string name);
	void Tic();
	DownloadManager();
	//void Detach(uint id);
	bool GetDownloadInfoEx(uint32 id, DownloadInfoEx& inf);
	void RequestPush(const GUID& guid, const address4& addr);
	bool CancelDownload(uint id);
	void Shutdown();
	bool StopDownload(ID id);
	bool StartDownload(ID id);
	void Start();
	bool HandleGIV(const GUID& guid, AsyncSocket* p_askt);
	int CountDownloads();
	int CountDownloaders();
	CompletedDownloads GetDownloaded();
	void AddCompleted(const std::string& name);
	void RemoveRecently(const std::string& name);
	
};

#endif //DOWNLOADMANAGER_H
