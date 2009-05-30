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

#ifndef UPLOADER_H
#define UPLOADER_H
#include "thread.h"
#include "asyncsocket.h"
#include "asyncfile.h"
#include "lib.h"
#include "types.h"
/*struct UploadInfo{
	UploadInfo():size(0){}
	uint32 ip;
	uint32 size;
	std::string file_name;
	std::string nick;
};
*/
struct request_error {
	const char* msg;
	request_error(const char* s):msg(s) {}
	int size() {return strlen(msg);}
};

class Lib;

class Uploader: public AsyncSocket {
	//current request
/*	HashSHA1 	sha1;
	HashMD5		md5;
	HashTTR		ttr;
	HashBP		bp;
*/
	bool		head;	
	int64 		left;
	int64 		right;
	bool 		keep_alive;
	std::string 	nick;
	address4 	address;
	
	bool bw_limit;
	bool active;
	int queue_pos;
	int queue_size;
	uint32 last_time;
	int64 uploaded_total;
	FileInfo lib_file;
	AsyncFile afile;
	std::string str_buffer;
	Mutex mx;
	int32 poll_time;
	
	void SendGeneralInfo();
	void ParseRequest();
	void StartUpload();
	bool OnRequest();
//	Lib* p_lib;
	std::string current_file_name;
	std::string current_urn;
	
protected:
	void OnReceive();
	void OnClose(int err);
	void OnSend();

public:
	UploadInfo GetUploadInfo();
	void Terminate();
	//Uploader(Sharelin* p);
	Uploader(AsyncSocket* p_askt); 
	void SetQueuePos(int pos, int size);
	void Tic();
	~Uploader();
	
};
#endif //UPLOADER_H
