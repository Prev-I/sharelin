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
#include "hash.h"
#include "downloader.h"
#include "searchmanager.h"
#include "partialfile.h"
class Sharelin;
class Downloader;
struct DownloadTask;
class SearchManager;
class DownloadManager;

struct DownloadRequest {
	std::string base_name;
	HashSHA1 sha1;
	HashMD5 md5;
	HashTTR ttr;
	HashED2K ed2k;
	HashBP bp;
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
	HashSHA1 sha1;
	HashTTR ttr;
	HashMD5 md5;
	HashED2K ed2k;
	int valid_min;
};

class Download: protected PartialFile, protected SearchClient{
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
	time_t search_time;
	GUID search_guid;
	//std::map <Downloader*, address4> downloaders;
	std::vector <Downloader*> downloaders;
	std::map <address4, SourceHost> sources;
	std::set <std::string> names;
	
	std::string file_name;
	HashSHA1 sha1;
	HashMD5 md5;
	HashTTR ttr;
	HashBP bp;
	HashED2K ed2k;
	
	Sharelin* p_sharelin;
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
	enum status_t {OFF, ACTIVE, SUSPEND, MOVING, FINISHED, VALIDATING} status;
	void StartSearch();
	void StopSearch();
	void SetStatus(status_t s);
	void OnSearchResult(const SearchResult& result);
	bool NeedDownloaders();
	void DoMove();
	
	
public:
	void TerminateAllDownloaders();
	bool Pause();
	bool Save();
	uint GetID();
	//Download(DownloadManager* p_dm, const std::string& fname, const std::string& pref_name = "", int64 sz = 0);
	
	Download(DownloadManager* p_dm);
	//bool Create(const HashSHA1* p_sha1, const HashTTR* p_ttr, const HashED2K* p_ed2k, 
	//		  const HashMD5* p_md5, int64 sz);
	bool Create(const DownloadRequest& rq);
	bool Load(const std::string& fname);
	~Download();
//	bool Create(const HashSHA1& hsha1, int64 sz);
	bool Open(const std::string& fname);
	void AddSource(const SourceHost& source);
	//void AddSource(const address4 addr, GUID g, const std::vector<address4>& hubs);
	void Tic();
	//void Detach(Downloader* p_dl, int reason);
	void SetHostMaxDownloaders(const address4& addr, int max);
	bool IsComplete();
	DownloadInfo GetInfo();
	DownloadInfoEx GetInfoEx();
	//bool Load(const std::string& fname);
	void AddHash(const HashSHA1& hash);
	void AddHash(const HashTTR& hash);
	void AddHash(const HashMD5& hash);
	void AddHash(const HashED2K& hash);
	void AddName(const std::string& str);
	void AddSource(const address4& addr, const std::string& uri = "");
	void AddSource(const address4& addr, const GUID& g, const std::vector<address4>& hubs);
	void AddBan(const address4& addr);
	HashSHA1 GetSHA1();
	HashMD5 GetMD5();
	HashTTR GetTTR();
	HashED2K GetED2K();
	void GetSources(std::vector<address4>& vec);
	void GetBanned(std::vector<address4>& vec);
	void GetNames(std::vector<std::string>& vec);
	//std::string GetPartialName();
	void Start();
	void OnTiger(Downloader* p_dl, const byte* p_buf, int len);
	bool Cancel();
	void OnSearchResults(const std::vector<SearchResult>& results);
	void UpdateFileSize(int64 sz);
	bool SetPreferredName(const std::string& str);
	void GetDownloadersInfo(std::vector<DownloaderInfo>& vec);
	bool HandleGIV(const GUID& guid, AsyncSocket* p_askt);
	std::string MapFileName();
	std::string TigerFileName();
	bool Paused() const;
	void Stop();
	
};

#endif //DOWNLOADFILE_H
