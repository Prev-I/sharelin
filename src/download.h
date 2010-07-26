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
#include <vector>
#include "hashes.h"
#include "downloader.h"
#include <boost/shared_ptr.hpp>
#include <boost/scoped_ptr.hpp>
#include <string>
#include "asyncfile.h"
#include "filemap.h"
#include "searchmanager.h"
#include "tigertree.h"
#include "period.h"

class Downloader;
class DownloadRequest;

struct DownloadInfo {
	ID id; //reserved
	std::string file_name;
	uint64 file_size;
	int avr_in;
	byte priority;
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

class DownloadSources;

class Download
{
	friend class DTRequestTigerTreeValidation;
	friend class DTRequestMove;
	friend class DTRequestHashValidation;
	friend class DLThread;
public:
	enum StatusType {TRANSFER, HASH, MOVE, DONE, PAUSED, QUEUED, STOPPED, ERROR, CANCELED} status_;
	enum FileIntegrity {INCOMPLETE, VALID, INVALID} integrity_;

private:
	typedef std::set<std::string> Names;
	typedef boost::scoped_ptr<TigerTree> TigerTreePtr;
	typedef boost::scoped_ptr<AsyncFile> FilePtr;
	typedef boost::shared_ptr<Search> SearchPtr;
	typedef std::list <Downloader*> Downloaders;

	
	FileMap::Ptr file_map_;
	TigerTreePtr tiger_;
	FilePtr file_;
	SearchPtr search_;
	uint64 file_size_;
	int thread_jobs_;
	byte priority_;
	
	DownloadSources* pSources_;
	bool active_;
	bool paused_;
	std::string base_name_;
	std::string default_uri_;
	std::string file_name_;
	std::string inf_name_;
	time_t search_timestamp_;
	Period periodSources_;
	Period periodSave_;
	GUID search_guid_;
	Downloaders downloaders_;
	Names names_;
	Mutex mx_net_;
	Mutex mx_data_;
	Mutex mx_file_;
	Mutex mxExtnet_;
	Hashes::SHA1 sha1_;
	Hashes::TTR ttr_;
	Hashes::MD5 md5_;
	Hashes::ED2K ed2k_;
	
	void ConnectSources();
	void DetachDownloader(Downloader* p);
	std::string GetName();
	void DoSearchRoutines();
	void UpdateDownloaders();
	void DoFileMove();
	void AddName(const std::string& str);
	void TerminateAllDownloaders();
	void SetFileSize(uint64 size);
	bool NeedSources();
	void StopSearch();
	bool Stop();
	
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
	void SetHostMaxDownloaders(const address4& addr, uint max);
	bool Cancel();
	bool HandleGIV(const GUID& guid, AsyncSocket* p_askt);
	void SetStopped();
	void SetPaused();
	void SetQueued();
	bool SetCanceled();
	bool Resume();
	bool Save();
	void Load();
	StatusType Status();
	bool Create(const DownloadRequest& rq);
	void SetPriority(byte priority);
	byte Priority();

};

#endif //DOWNLOADFILE_H
