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

#ifndef DOWNLOADER_H
#define DOWNLOADER_H

#include "asyncsocket.h"
#include "types.h"
#include "buffer.h"
#include "hashes.h"
#include <boost/shared_ptr.hpp>
#include "filemap.h"

struct QueueInfo 
{
	QueueInfo(): pos(0), total(0), poll_max(0), poll_min(0), time_polled(0) {};
	int pos;
	int total;
	int poll_max;
	int poll_min;
	uint32 time_polled;
	std::string name;
};

struct DownloaderInfo 
{
	DownloaderInfo(): offset(0), length(0), received_total(0), queue_pos(0), queue_total(0) {};
	enum {CONNECTING, CLOSING, TIGER, FILE};
	int task;
	int status;
	uint64 offset;
	uint64 length;
	uint64 received_total;
	address4 address;
	int queue_pos;
	int queue_total;
	std::string queue_name;
	int avr_in;
	bool pushed;
};


class Download;
class PartialFile;

class Downloader: public AsyncSocket 
{
	friend class Download;
	
public:
	enum status_t {INIT, IDLE, CONNECT, TRANSFER, REPLY, QUEUED, CLOSED};
	enum task_t {FILE, TIGER};
	enum close_reason_t {BUSY = 1, ERROR, NOFILE, TIMEOUT, CONNECT_TIMEOUT, SLOW, NOWORK};

private:
	static int instance_count;
	
	struct bad_reply 
	{
		std::string reason;
		bad_reply(const std::string& r):reason(r) {}
		bad_reply() {}
	};
	
	Download* download_;
	
	uint32 queued_;
	QueueInfo queue_;
	int retry_after_;
	std::string tiger_uri_;
	Buffer buffer_;
	address4 address_;
	std::string reply_buf_;
	bool bw_limit_;
	uint32 last_time_;
	GUID guid_;
	std::string file_uri_;
	Mutex mx_;
	void OnReceive();
	void OnClose(int err);
	void OnConnect();
	void ProcessReply();
	void Terminate(close_reason_t reason);
	void UpdateQueue(const std::string& str);
	FileRangeList ranges_;
	void Reset();
	bool pushed_;
	
	std::string chat_;
	uint64 received_total_;
	time_t transfer_start_;
	task_t task_;
	status_t status_;
	close_reason_t close_reason_;
	
	uint64 length_;
	uint64 offset_;
	uint64 received_;
	uint64 total_;
	
	
	void OnData(const byte* p_buf, int len);
	void RequestSomething();
	void CancelPart();
	
public:
	Downloader(Download* p, const address4& addr, const std::string& uri);
	void Assign(AsyncSocket* p);
	void Connect();
	address4 Address();
	DownloaderInfo Info();
	void Tic();
	static int Count();
	~Downloader();
	int CloseReason();
	int Status();
	//void Close();
};

#endif //DOWNLOADER_H

