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
#include "hash.h"
#include "partialfile.h"

struct QueueInfo {
	QueueInfo(): pos(0), total(0), poll_max(0), poll_min(0), time_polled(0) {};
	int pos;
	uint32 time_polled;
	int total;
	int poll_max;
	int poll_min;
	std::string name;
};

struct DownloaderInfo {
	DownloaderInfo(): offset(0), length(0), queue_pos(0), queue_total(0) {};
	enum {CONNECTING, CLOSING, TIGER, FILE};
	int task;
	int64 offset;
	int64 length;
	address4 address;
	int queue_pos;
	int queue_total;
	std::string queue_name;
	int avr_in;
	std::string file_name;
	bool pushed;
};

class Download;

class Downloader: public AsyncSocket {
	friend class Download;
	
public:
	enum task_t {FILE = 1, TIGER};
	enum status_t {IDLE = 1, DATA, REPLY, QUEUED, CONNECTING, CLOSED};
	enum close_reason_t {BUSY = 1, ERROR, NOFILE, TIMEOUT, ABORT, CONNECT_TIMEOUT, SLOW};
	enum {NONE = 0};

private:
	static int instance_count;
	
	struct bad_reply {
		std::string reason;
		bad_reply(const std::string& r):reason(r){}
		bad_reply() {}
	};
	FileFragment fragment;
	uint32 queued;
	QueueInfo queue;
	HashSHA1 sha1;
	HashTTR ttr;
	int64 total;
	std::string file_name;
	bool abort;
	bool waiting_reply;
	int retry_after;
	//DownloadTask mytask;
	Download* p_download;
	Buffer buffer;
	int queue_pos;
	address4 address;
	std::string reply_buf;
	bool bw_limit;
	uint32 last_time;
	GUID guid;
	std::vector<address4> hubs;
	Mutex mx;
	void OnReceive();
	void OnClose(int err);
	void OnConnect();
	bool BeginRequest();
	status_t ProcessReply();
	void Terminate(close_reason_t reason);
//	int close_reason;
	void UpdateQueue(const std::string& str);
	std::map<int64, int64> ranges;
	void Reset();
	bool pushed;
	
	std::string chat;
	uint64 received_total;
	time_t transfer_start;
	task_t task;
	status_t status;
	close_reason_t close_reason;
	
	int64 received_length;
	int64 content_length;
	
	void OnData(const byte* p_buf, int len);
	
public:
	//void Close();
	std::map<int64, int64> GetRanges();
	int GetStatus();
	Downloader(Download* p, const address4& addr);
	Downloader(Download* p, const address4& addr, AsyncSocket* p_askt);
	address4 Address();
	DownloaderInfo GetInfo();
	void Abort();
	void Tic();
	static int Count();
	bool IsDownloading();
	~Downloader();
	int CloseReason();
	bool IsQueued();
	int Status();
	//void Close();
};

#endif //DOWNLOADER_H

