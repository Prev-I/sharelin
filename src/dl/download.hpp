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

#ifndef DL_DOWNLOAD_HPP
#define DL_DOWNLOAD_HPP

#include <set>
#include <map>
#include <stdexcept>
#include <ctime>

#include <boost/shared_ptr.hpp>
#include <boost/enable_shared_from_this.hpp>

#include "types.hpp"
#include "../asynctask.hpp"
#include "period.hpp"
#include "../file.hpp"
#include "filemapptr.hpp"
#include "../filemap.hpp"
#include "tigertree.hpp"
#include "../asynchash.hpp"
#include "../asynccopy.hpp"
#include "ip.hpp"
#include "guid.hpp"
#include "../netfwd.hpp"
#include "../share/weakinfo.hpp"
#include "../search/defs.hpp"
#include "../sourcehost.hpp"
#include "io.hpp"
#include "../search/searcher.hpp"
#include "downloader.hpp"
#include "downloaders.hpp"
#include "range_destribute.hpp"
#include "../traf_client.hpp"
#include "bytes_receive_buffer.hpp"
#include "file_receive_buffer.hpp"

namespace dl {

class Manager;

class Download: public boost::enable_shared_from_this<Download>
{
public:
	struct BadStatus: public std::runtime_error
	{
		BadStatus(const char* msg): std::runtime_error(msg) {}
	};

	enum StatusType {TRANSFER, HASH, MOVE, PAUSE, STOP, ERROR};
	enum PriorityType {LOW = 0, BELOW, NORMAL, ABOVE, HIGH};

	Download(Manager&, Id);
	StatusType Status() const { return status_; }
	uint Priority() const { return priority_; }
	void Priority(unsigned); 
	Id GetId() const { return id_; }
	share::WeakInfo GetFileInfo() const { return fileInfo_; }
	FileMapPtr GetFileMap() { return pFileMap_; }
	uint AvrRate() const;
	uint CountSources() const { return sources_.size(); }
	uint CountDownloaders() const { return downloaders_.size(); }
	std::string DefaultURN() const;

	bool hasSource(Guid guid);
	void onGiv(TcpSocketPtr pSock, ip::Endpoint endpoint);
	void Open(const std::string& path);
	void Resume();
	void Stop();
	void Pause();
	void OnTimer( std::time_t now );
	void Detach(Downloader::Ptr);
	void Cancel();
	void AddSource(const SourceHost& host);
	void OnFileSize(file_offset_t size);
	void SaveParams();
	void FileUpdated();
	void OnTiger(const TigerTree& t);

	template <typename T> void Dump(T out) 
	{ 
		std::copy(downloaders_.begin(), downloaders_.end(), out); 
	}

	template <typename T> void CopySources(T out)
	{
		for(Sources::iterator i = sources_.begin(); i != sources_.end(); ++i)
			*out++ = *(i->second);
	}

private:
	typedef std::map<ip::Endpoint, SourceHostEx::Ptr> Sources;
	typedef boost::shared_ptr<BytesReceiveBuffer> BytesBufferPtr;
	typedef boost::shared_ptr<FileReceiveBuffer> FileBufferPtr;

	void LoadParams();
	void FileComplete();
	void CloseDownloaders();
	void CancelTasks();
	void ConnectSource();
	void Hashed(const async_hash::Result&);
	void Copied(const async_copy::Result&);
	void DetachMe();
	bool AllowDownloader() const;
	void Push(ip::Endpoint);
	void validate();
	std::string InfPath();
	bool is_connected(ip::Endpoint) const;
	void on_connected(const bs::error_code&, Downloader::Ptr);
	void assign_task(Downloader::Ptr);
	void on_file(const bs::error_code&, FileBufferPtr, Downloader::Ptr);
	void on_tiger(const bs::error_code&, BytesBufferPtr, Downloader::Ptr);
	void handle_error(const bs::error_code&, Downloader::Ptr);
	void downloaders_tick();

	static uint momentDlrs_;
	static std::time_t moment_;

	Manager& manager_;
	Id id_;
	share::WeakInfo fileInfo_;
	FileMapPtr pFileMap_;
	StatusType status_;
	uint priority_;
	File file_;
	util::Period periodSources_;
	util::Period periodSave_;
	srch::Searcher searcher_;
	Sources sources_;
	Downloaders downloaders_;
	async_task::Work work_;
	RangeDestribute range_destribute_;
	TrafClient traf_;
};

} // namespace dl

#endif //DL_DOWNLOAD_HPP

