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

#ifndef DOWNLOADER_IMPL_HPP
#define DOWNLOADER_IMPL_HPP

#include <vector>
#include <ostream>
#include <string>

#include <boost/enable_shared_from_this.hpp>

#include "types.hpp"
#include "ip.hpp"
#include "io.hpp"
#include "byterange.hpp"
#include "sourcehost.hpp"
#include "downloader.hpp"
#include "traf_client.hpp"
#include "g2queueinfo.hpp"
#include "receiver.hpp"
#include "bytes_receive_buffer.hpp"
#include "file_receive_buffer.hpp"

class TrafManager;

class DownloaderImpl: public Downloader, public boost::enable_shared_from_this<DownloaderImpl>
{
public:
	DownloaderImpl(Download& dl, SourceHostEx::Ptr);	
	DownloaderImpl(Download& dl, TcpSocketPtr pSock, SourceHostEx::Ptr);	
	~DownloaderImpl();

	uint AvrRate() const { return traf_.rate(); }
	bool Pushed() const { return pushed_; }
	TaskType task() const { return task_; }
	uint QueuePos() const { return qinfo_.position; }
	StatusType status() const { return status_; }
	ByteRange range() const { return myRange_; }
	uint QueueTotal() const { return qinfo_.length; }	
	bool HasTiger() const { return !tigerUri_.empty(); }
	uint64 Transferred() const { return traf_.total(); }
	SourceHostEx::Ptr HostInfo() const { return pHost_; }
	uint CompletedTasks() const { return tasksCount_; }
	void Connect();
	Ranges ranges() const { return ranges_; }

	void Close();
	void OnTimer( std::time_t );
	void FetchTiger();
	void fetch_file(std::string, File, ByteRange);

	static uint Count() { return instanceCount_; }
	
private:
	typedef boost::shared_ptr<BytesReceiveBuffer> BytesBufferPtr;
	typedef boost::shared_ptr<FileReceiveBuffer> FileBufferPtr;

	enum {CONNECT_EXPIRED = 10};
	enum {BUFFER_SIZE = 10*1024};
	enum {MAX_LENGTH = 128*1024};

	void Push();
	void DetachMe();
	void HandleResponse();
	void UpdateQueue(const std::string&);
	void OnConnected(const bs::error_code&);
	void ComposeCommonHeaders(std::ostream&);
	void OnHeadersSent(const bs::error_code&);
	void OnHeadersReceived(const bs::error_code&);
	void on_tiger(const bs::error_code&, BytesBufferPtr);
	void on_file(const bs::error_code&, FileBufferPtr);


	TcpSocketPtr pSocket_;
	Download& download_;
	ba::streambuf response_;
	ba::streambuf request_;
	File file_;
	std::time_t timestamp_;
	Ranges ranges_;
	ByteRange myRange_;
	std::string tigerUri_;
	g2::QueueInfo qinfo_;
	bool pushed_;
	StatusType status_;
	SourceHostEx::Ptr pHost_;
	TaskType task_;
	uint tasksCount_;
	TrafClient traf_;
	Receiver receiver_;
	
	static uint instanceCount_;
};

#endif //DOWNLOADER_IMPL_HPP

