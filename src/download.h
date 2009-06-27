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
class Downloader;
struct DownloadTask;
class SearchManager;
class DownloadManager;

struct DownloadRequest {
	DownloadRequest(): size(0) {}
	std::string base_name;
	Hashes::SHA1 sha1;
	Hashes::MD5 md5;
	Hashes::TTR ttr;
	Hashes::ED2K ed2k;
	Hashes::BP bp;
	uint64 size;
	std::map <address4, std::string> sources;
};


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
		bool banned;
		int max_downloads;
		uint32 try_after;
		int downloads;
		SourceHost();
		std::vector<address4> hubs;
		GUID guid;
		std::string uri;
		int failures;
	};
	
	//bool search_active;
	time_t time_search;
	GUID search_guid;
	//std::map <Downloader*, address4> downloaders;
	std::vector <Downloader*> downloaders;
	std::map <address4, SourceHost> sources;
	std::set <std::string> names;
	PartialFile* p_file;
	time_t time_save;
	time_t time_sources;
	bool search_active;
	std::string move_name;
	
	std::string file_name;
	Hashes::SHA1 sha1;
	Hashes::MD5 md5;
	Hashes::TTR ttr;
	Hashes::BP bp;
	Hashes::ED2K ed2k;
	
	DownloadManager* p_downloadmgr;
	int tiger_downloaders;
	Period period_connect_sources;
	Period period_save;
	Mutex mx_net;//_downloaders;
	Mutex mx_data;
	Mutex mx_file;
	void CreateDownloader(const SourceHost& src);
	void ConnectSources();
	//void FinishDownload();
	ID id;
	void DetachDownloader(Downloader* p);
	//void TerminateDownloader(Downloader* p_dl);
	std::string GetName();
	std::string base_name;
	std::string exact_source;
	//enum status_t {OFF, ACTIVE, SUSPEND, MOVING, FINISHED, VALIDATING} status;
	enum status_t {INIT, GATHER, ACTIVE, PAUSE, HASH, MOVE, DONE, ERROR} status;
	void DoSearch();
	void StopSearch();
	void SetStatus(status_t s);
	void OnSearchResult(const SearchResult& result);
	bool NeedDownloaders();
	void UpdateDownloaders();
	void DoMove();
	
	
public:
	void TerminateAllDownloaders();
	bool Pause();
	bool Save();
	uint GetID();
	Download(DownloadManager* p_dm);
	bool Create(const DownloadRequest& rq);
	bool Load(const std::string& fname);
	~Download();
	void AddSource(const SourceHost& source);
	void Tic();
	void SetHostMaxDownloaders(const address4& addr, int max);
	bool IsComplete();
	DownloadInfo GetInfo();
	DownloadInfoEx GetInfoEx();
	//bool Load(const std::string& fname);
	void AddHash(const Hashes::SHA1& hash);
	void AddHash(const Hashes::TTR& hash);
	void AddHash(const Hashes::MD5& hash);
	void AddHash(const Hashes::ED2K& hash);
	void AddName(const std::string& str);
	void AddSource(const address4& addr, const std::string& uri = "");
	void AddSource(const address4& addr, const GUID& g, const std::vector<address4>& hubs);
	void AddBan(const address4& addr);
	Hashes::SHA1 GetSHA1();
	Hashes::MD5 GetMD5();
	Hashes::TTR GetTTR();
	Hashes::ED2K GetED2K();
	void GetSources(std::vector<address4>& vec);
	void GetBanned(std::vector<address4>& vec);
	void GetNames(std::vector<std::string>& vec);
	//std::string GetPartialName();
	void Start();
	void OnTiger(Downloader* p_dl, const byte* p_buf, int len);
	bool Cancel();
	void OnSearchResults(const std::vector<SearchResult>& results);
	bool SetBaseName(const std::string& str);
	void GetDownloadersInfo(std::vector<DownloaderInfo>& vec);
	bool HandleGIV(const GUID& guid, AsyncSocket* p_askt);
	std::string MapFileName();
	std::string TigerFileName();
	bool Paused() const;
	void Stop();
	
};

#endif //DOWNLOADFILE_H
