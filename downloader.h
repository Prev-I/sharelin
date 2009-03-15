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

struct DownloadTask {
	DownloadTask();
	HashSHA1 sha1;
	int64 offset;
	int64 length;
	int64 current;
	bool keep_alive;
	int64 file_size;
	std::string file_name;
	bool get_tiger;
};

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
	
	static int instance_count;
	
	struct bad_reply {
		std::string reason;
		bad_reply(const std::string& r):reason(r){}
		bad_reply() {}
	};
	uint32 queued;
	QueueInfo queue;
	HashSHA1 sha1;
	HashTTR ttr;
	int64 offset;
	int64 length;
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
	bool get_tiger;
	Mutex mx;
	void OnReceive();
	void OnClose(int err);
	void OnConnect();
	bool BeginRequest();
	int ProcessReply();
	void Terminate(int reason);
	int close_reason;
	void UpdateQueue(const std::string& str);
	std::map<int64, int64> ranges;
	void Reset();
	bool pushed;
	enum {IDLE, FILE, TIGER, QUEUED, CONNECTING};
	int status;
	
public:
	//void Close();
	std::map<int64, int64> GetRanges();
	enum {NONE = 0, BUSY, ERROR, NOFILE, TIMEOUT, ABORT, CONNECT_TIMEOUT};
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

