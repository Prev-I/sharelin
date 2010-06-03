/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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

#ifndef DOWNLOAD_HPP
#define DOWNLOAD_HPP

#include "sharedfileinfo.hpp"
#include "types.hpp"
#include "structures.hpp"
#include <stdexcept>
#include "asynctask.hpp"
#include <boost/shared_ptr.hpp>
#include <set>
#include <map>
#include "period.hpp"
#include "sharedfile.hpp"
#include "filemapptr.hpp"
#include "filemap.hpp"
#include "tigertree.hpp"
#include "asynchash.hpp"
#include "asynccopy.hpp"
#include <boost/enable_shared_from_this.hpp>
#include "io.hpp"
#include "ip.hpp"
#include "guid.hpp"

class Application;
class AsyncHash;
class Downloader;
class G2Searcher;

class Download: public boost::enable_shared_from_this<Download>
{
	typedef boost::shared_ptr<Downloader> DownloaderPtr;
public:

	enum StatusType {TRANSFER, HASH, MOVE, PAUSE, STOP, ERROR};
	enum PriorityType {LOW = 0, BELOW, NORMAL, ABOVE, HIGH};

	Download(Application& app);
	StatusType Status() const { return status_; }
	uint Priority() const { return priority_; }
	SFInfoPtr GetFileInfo() const { return pFileInfo_; }
	void Open(const std::string& path);
	void Resume();
	void Stop();
	void OnTimer();
	void Detach(DownloaderPtr);
	void OnIdle(DownloaderPtr);
	void Cancel();
	FileMapPtr GetFileMap() { return pFileMap_; }
	void AddSource(const SourceHost& host);
	void OnFileSize(file_offset_t size);
	void SaveParams();
	uint AvrRate() const;
	uint CountSources() const { return sources_.size(); }
	uint CountDownloaders() const { return downloaders_.size(); }
	std::string DefaultURN() const;
	void FileUpdated();
	void OnTiger(const Hashes::TigerTree& t);
	template <typename T> void Dump(T out) { std::copy(downloaders_.begin(), downloaders_.end(), out); }
	void Push(GUID guid, ip::Endpoint hub);
	bool HandleGIV(ba::ip::tcp::socket&, GUID, ip::Endpoint);

private:
	typedef std::set<DownloaderPtr> DownloadersContainer;
	typedef std::map<GUID, SourceHostEx::Ptr> SourcesContainer;

	void LoadParams();
	void FileComplete();
	void CloseDownloaders();
	void CancelTasks();
	void ConnectSources();
	void Hashed(const async_hash::Result&);
	void Copied(const async_copy::Result&);
	void DetachMe();
	bool AllowDownloader();
	std::string InfPath();

	Application& app_;
	SFInfoPtr pFileInfo_;
	FileMapPtr pFileMap_;
	StatusType status_;
	uint priority_;
	DownloadersContainer downloaders_;
	SourcesContainer sources_;
	SharedFile file_;
	Time::Period periodSources_;
	boost::shared_ptr<G2Searcher> pSearcher_;
	async_task::Handle task_;
};


#endif //DOWNLOAD_HPP

