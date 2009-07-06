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

#ifndef DOWNLOADFILE_H
#define DOWNLOADFILE_H

#include "types.h"
#include "thread.h"
#include "period.h"
#include <vector>
#include "hashes.h"
#include "downloader.h"
#include "searchmanager.h"
#include "partialfile.h"
#include "sharemanager.h"

class Downloader;
struct DownloadTask;
class SearchManager;
class DownloadManager;

struct DownloadInfo {
	std::string file_name;
	int64 file_size;
	int downloaders;
	int total_chunks;
	int missing_chunks;
	int avr_in;
	int id;
	bool paused;
	bool moving;
	int total_sources;
	std::vector<DownloaderInfo> downloaders_info;
};

struct DownloadInfoEx: public DownloadInfo {
	DownloadInfoEx(const DownloadInfo& inf): DownloadInfo(inf) {}
	DownloadInfoEx() {}
	std::vector<Chunk> chunks;
	std::vector<std::string> names;
	std::vector<address4> sources;
	bool tiger;
	Hashes::SHA1 sha1;
	Hashes::TTR ttr;
	Hashes::MD5 md5;
	Hashes::ED2K ed2k;
	int valid_min;
};

class Download: protected SearchClient{
	struct SourceHost {
		address4 address;
		bool banned; //not implemented
		int max_downloads;
		uint32 try_after;
		int downloads;
		SourceHost();
		std::vector<address4> hubs;
		GUID guid;
		std::string uri;
		int failures;
	};
	
	typedef std::map <address4, SourceHost> Sources;
	enum status_t {INIT, GATHER, ACTIVE, PAUSE, HASH, MOVE, DONE, ERROR} status;
	
	Sources sources_;
	SharedFile myfile_;
	time_t time_search;
	time_t time_update;
	time_t time_sources;
	GUID search_guid;
	std::vector <Downloader*> downloaders;
	PartialFile* p_file;
	bool search_active;
	std::string move_name;
	DownloadManager* p_downloadmgr;
	int tiger_downloaders;
	Period period_connect_sources;
	Mutex mx_net;
	Mutex mx_data;
	Mutex mx_file;
	ID id;
	
	void CreateDownloader(const SourceHost& src);
	void ConnectSources();
	void DetachDownloader(Downloader* p);
	std::string GetName();
	void DoSearch();
	void StopSearch();
	void SetStatus(status_t s);
	void OnSearchResult(const SearchResult& result);
	bool NeedDownloaders();
	void UpdateDownloaders();
	void DoMove();
	void UpdateShareManager();
	void AddName(const std::string& str);
	void TerminateAllDownloaders();
	
public:
	Download(DownloadManager* p_dm);
	~Download();
	bool Pause();
	uint GetID();
	bool Create(const DescriptiveFileInfo& rq);
	bool Load(const SharedFile& f);
	void Tic();
	bool IsComplete();
	DownloadInfo GetInfo();
	DownloadInfoEx GetInfoEx();
	void AddSource(const std::string& addr);
	void AddSource(const address4& addr, const GUID& g, const std::vector<address4>& hubs);
	void AddSource(const SourceHost& source);
	void GetSources(std::vector<address4>& vec);
	void GetNames(std::vector<std::string>& vec);
	void SetHostMaxDownloaders(const address4& addr, int max);
	void Start();
	void OnTiger(Downloader* p_dl, const byte* p_buf, int len);
	bool Cancel();
	void OnSearchResults(const std::vector<SearchResult>& results);
	void GetDownloadersInfo(std::vector<DownloaderInfo>& vec);
	bool HandleGIV(const GUID& guid, AsyncSocket* p_askt);
	std::string MapFileName();
	std::string TigerFileName();
	bool Paused() const;
	void Stop();

};

#endif //DOWNLOADFILE_H
