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
#include "sharemanager.h"
#include <boost/shared_ptr.hpp>
#include <boost/scoped_ptr.hpp>
#include <string>
#include "filemap.h"

struct DownloadTask;
class Downloader;
class SearchManager;
class DownloadManager;
class TigerTree;
class AsyncFile;

struct DownloadInfo {
	std::string file_name;
	uint64 file_size;
	int avr_in;
	bool paused;
	bool moving;
	int total_sources;
	std::vector<DownloaderInfo> downloaders;
	int status;
	std::vector<std::string> names;
	bool tiger;
	Hashes::SHA1 sha1;
	Hashes::TTR ttr;
	Hashes::MD5 md5;
	Hashes::ED2K ed2k;
	int valid_min;
	FileMap::Ptr file_map;
};

class Download: protected SearchClient{
	friend class DTRequestTigerTreeValidation;
	friend class DTRequestMove;
	friend class DTRequestHashValidation;
	friend class DLThread;
public:
	enum StatusType {TRANSFER, HASH, MOVE, DONE, ERROR, CANCELED} status_;
	enum FileIntegrity {INCOMPLETE, VALID, INVALID} integrity_;

private:
	struct SourceHost {
		SourceHost(): max_downloads(1), try_after(0), downloads(0), failures(0) {}
		address4 address;
		int max_downloads;
		uint32 try_after;
		int downloads;
		std::vector<address4> hubs;
		GUID guid;
		std::string uri;
		int failures;
	};
	
	typedef std::map <address4, SourceHost> Sources;
	typedef std::set<std::string> Names;
	typedef boost::scoped_ptr<TigerTree> TigerTreePtr;
	typedef boost::scoped_ptr<AsyncFile> FilePtr;

	
	FileMap::Ptr file_map_;
	TigerTreePtr tiger_;
	FilePtr file_;
	uint64 file_size_;
	int thread_jobs_;
	
	Sources sources_;
	bool active_;
	std::string base_name_;
	std::string default_uri_;
	std::string file_name_;
	std::string inf_name_;
	time_t time_search_;
	time_t time_save_;
	time_t time_sources_;
	GUID search_guid_;
	std::vector <Downloader*> downloaders_;
	Names names_;
	bool search_active_;
	Mutex mx_net_;
	Mutex mx_data_;
	Mutex mx_file_;
	Hashes::SHA1 sha1_;
	Hashes::TTR ttr_;
	Hashes::MD5 md5_;
	Hashes::ED2K ed2k_;
	
	void ConnectSources();
	void DetachDownloader(Downloader* p);
	std::string GetName();
	void DoSearch();
	void StopSearch();
	void OnSearchResult(const SearchResult& result);
	void UpdateDownloaders();
	void DoFileMove();
	void AddName(const std::string& str);
	void TerminateAllDownloaders();
	void SetFileSize(uint64 size);
	bool NeedSources();
	
public:
	void OnFileContent(const byte* buf, uint64 offset, uint64 length, uint64 total);
	void OnTigerTree(const byte* buf, uint64 length);
	FileMap::Ptr GetFileMap();
	bool NeedTigerTree();
	
	Download(const std::string& name);
	~Download();
	void Tic();
	void GetInfo(DownloadInfo& info);
	void AddSource(const std::string& addr);
	void AddSource(const address4& addr, const GUID& g, const std::vector<address4>& hubs);
	void AddSource(const SourceHost& source);
	void SetHostMaxDownloaders(const address4& addr, int max);
	bool Cancel();
	bool HandleGIV(const GUID& guid, AsyncSocket* p_askt);
	void Stop();
	bool Save();
	void Load();
	void Resume();
	bool Active();
	StatusType Status();
	bool Create(const DownloadRequest& rq);

};

#endif //DOWNLOADFILE_H
