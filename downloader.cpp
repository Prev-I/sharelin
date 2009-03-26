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

#include "download.h"
#include "misc.h"
#include "verbose.h"
#include "settings.h"
#include "trafmanager.h"
#include "downloader.h"
#include <string.h>
#include <sstream>

extern Settings settings;
extern TrafManager traf_manager;

int Downloader::instance_count = 0;

address4 Downloader::Address() {
	return address;
}

int Downloader::Count()
{
	return instance_count;
}

Downloader::~Downloader()
{
	instance_count--;
	traf_manager.Erase(this);
}

void Downloader::Reset()
{
	bw_limit = false;
	queue_pos = 0;
	abort = false;
	last_time = time(0);
	SetMaxIn(1024);
	queued = false;
	received_total = 0;
}

Downloader::Downloader(Download* p, const address4& addr, AsyncSocket* p_askt)
{
	retry_after = 0;
	instance_count++;
	pushed = true;
	address = addr;
	p_download = p;
	Reset();
	traf_manager.Register(this, SocketType::UNMANAGED);
	Assign(p_askt);
	status = IDLE;
//	address.ip = p_askt->GetHostIp();
}

Downloader::Downloader(Download* p, const address4& addr)
{
	retry_after = 0;
	instance_count++;
	pushed = false;
	Reset();
	p_download = p;
	address = addr;
	traf_manager.Register(this, SocketType::UNMANAGED);
	Connect(address.ip, address.port, 5);
	status = CONNECTING;
}

void Downloader::OnClose(int err)
{
	if(err == 60) 
		close_reason = CONNECT_TIMEOUT;
	else 
		close_reason = ERROR;
}

void Downloader::OnConnect()
{
	verb.bas << "Downloader connected: " + AddrToStr(address) << verb.flush;
//	p_download->OnIdleDownloader(this);
	status = IDLE;
}

void Downloader::Abort()
{
	abort = true;
	if(IsConnecting()) {
		Terminate(ABORT);
	}
}

void Downloader::Terminate(close_reason_t reason)
{
	close_reason = reason;
	status = CLOSED;
	std::string str_reason;
	switch(reason) {
		case SLOW: str_reason = "transfer is too slow"; break;
		case BUSY: str_reason = "host is busy"; break;
		case ERROR: str_reason = "unknown error"; break;
		case NOFILE: str_reason = "host has no file"; break;
		case TIMEOUT: str_reason = "timeout"; break;
		case ABORT: str_reason = "abort"; break;
		case CONNECT_TIMEOUT: str_reason = "connection timed out"; break;
	}
	
	if(received_total) {
		verb.adv << "Terminating downloader " <<IpToStr(GetHostIp()) << " reason: " << str_reason << verb.flush;
	}
	
	AsyncSocket::Close();
}

int Downloader::CloseReason()
{
	return close_reason;
}

int Downloader::Status()
{
	return status;
}

void Downloader::OnData(const byte* p_buf, int len)
{
	//return;
	received_length += len;
	received_total += len;
	
//	if(task == TIGER) std::cout << "TIGER" << std::endl;
//	if(task == FILE) std::cout << "FILE" << std::endl;
	if( (received_length > content_length) || (task == FILE && received_length > fragment.Length()) ) {
		verb.dev << "OnData: terminating downloader with error" << verb.flush;
		Terminate(ERROR);
		return;
	}
	
	if(task == TIGER) {
		buffer.Put(p_buf, len);
		if(received_length == content_length) {
			p_download->OnTiger(this, buffer.Get(), buffer.Size());
			status = IDLE;
		}
	}
	
	if(task == FILE) {
		//std::cout << "Writing fragment " << len << std::endl;
		fragment.Write(p_buf, len);
		if(received_length == content_length) {
			status = IDLE;
		}
	}

}

void Downloader::OnReceive()
{
	//MLock lock(mx);
	last_time = time(0);
	char buf[1024];
	int received = Receive(buf, 1024);
	if(received <= 0) {
		std::cout << "Downloader::OnReceive received <= 0";
		Terminate(ERROR);
	}
	
	if(GetAvrIn() > GetMaxIn()) {
		//std::cout << "BW LIMIT " << GetMaxIn() / 1024 << std::endl;
		bw_limit = true;
		ModifyPollFlags(0, POLLIN);
	}
	
	int data_offset = 0;
	
	if(status == REPLY) {
		
		char* p = (char*)memmem(buf, received, "\r\n\r\n", 4);
		if(p == 0) {
			reply_buf += std::string(buf, received);
			if(reply_buf.size() > 100*1024) {
				std::cout << "Download buffer overflow. Closing." << std::endl; 
				//p_download->Detach(this, ERROR);
				Terminate(ERROR);
			}
		} else {
			int len = 0;
			for(char* c = buf; c != p; c++) len++;
			std::string s(buf, received);
			assert(s.find("\r\n\r\n") == len);
			reply_buf += std::string(buf, len);
			data_offset = len + 4;
			//std::cout << "R:" << received << " L:" << len << " D:" << data_offset << std::endl;
			if(ProcessReply() == CLOSED) {
				//exit(0);
				return;
			}
//	return;
		}
	}
	
	if(status == DATA && data_offset < received) {
		//std::cout << data_offset << " " << received << std::endl << std::flush;
		OnData((byte*)buf + data_offset, received - data_offset);
	}
	
		//int code = ProcessReply();
/*		switch (ProcessReply()) {
			case 200:
			case 206: {
				int count = 0;
				//p += 4;
				while(p + 4 + count != buf + received) count++;
				if(count) buffer.Put((byte*)(p + 4), count);
			}
			break;
			case 503:{
				std::string str_busy = "Host " + AddrToStr(address) + " busy to upload.";
				if(queued) {
					str_busy += " Waiting in queue " + itos(queue.pos) + 
							" of " + itos(queue.total);
					verb.bas << str_busy << verb.flush;
				}
				else {
					verb.bas << str_busy << verb.flush;
					Terminate(BUSY);
				}
			}
			break;
			default:
				Terminate(ERROR);
		}
	}
	else {
		int left = length - buffer.Size();
		if(received > left) {
			verb.bas << "Received more than need. Need: " <<
					itos(left) << " got: " << itos(received) << verb.flush;
			Terminate(ERROR);
			return;
		}
		buffer.Put((byte*)buf, received);
		if(buffer.Size() == length) {
			if(task == TIGER)
				p_download->OnTiger(this, buffer.Get(), buffer.Size());
			else 
				p_download->OnReceived(this, buffer.Get(), buffer.Size(), offset, total);	
			
			status = IDLE;	
			//}
		}
	}
	*/
}

/*
	std::string s; 
	s += "Server: Sharelin 0.1.0\r\n";
	s += "Remote-IP: " + IpToStr(AsyncSocket::GetHostIp())+"\r\n";
	if(keep_alive)
		s += "Connection: Keep-Alive\r\n";
	s += "Accept-Ranges: bytes\r\n";
	s += "X-PerHost: " + itos(settings.net.uploads_per_host) + "\r\n";
	s += "X-Nick: " + settings.general.user_name + "\r\n";
	s += "X-Features: gnutella2/\r\n";
	s += "Content-Length: " + itos64(right - left + 1) + "\r\n";
	s += "Content-Range: bytes=" + itos64(left)+"-" + 
			itos64(right) + "/" + itos64(upfile.Size()) + "\r\n";
	SendString(s);

*/

/*
Alt-Location: http://201.29.138.253:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-10-17T16:17Z, http://90.51.37.48:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-10-17T16:19Z, http://201.27.171.34:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-10-17T16:21Z, http://189.5.37.155:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-10-17T16:22Z, http://189.32.207.181:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-10-17T16:22Z, http://189.24.155.113:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-10-17T16:24Z
*/

Downloader::status_t Downloader::ProcessReply()
{
	std::vector<std::string> lines;
	SplitStr(reply_buf, lines, "\r\n");
	
	//if(reply_buf.find("X-Available-Ranges") != std::string::npos) {
		//std::cout << "REPLY: " <<IpToStr(GetHostIp()) << std::endl;
		//for(int i = 0; i < lines.size(); i++) std::cout << lines[i] << std::endl;
	//}
	
	//std::cout << "\n\n\nCHAT: " << IpToStr(GetHostIp()) << std::endl;
	//std::cout << chat << "REPLY" << std::endl << reply_buf << std::endl;
//	std::cout << std::endl << lines[0] << std::endl << std::endl;
	chat += "\n\n" + reply_buf;
	
	int reply_code;
	if(sscanf(lines[0].c_str(), "HTTP/1.1 %d", &reply_code) < 1) {
		verb.fix << "Bad reply: " << lines[0] << verb.flush;
		std::cout << "Bad reply: " << lines[0] << std::endl;
		Terminate(ERROR);
		return CLOSED;
	}
	int64 send_offset = 0, send_length = 0, total = 0;
//	usleep(1000000);
//		return CLOSED;
	
	for(std::vector<std::string>::iterator i = lines.begin(); i != lines.end(); i++) {
		
		if(i->find("X-Available-Ranges: bytes ") == 0) {
			std::vector<std::string> sranges;
			SplitStr(i->substr(26), sranges, ",");
			std::vector<std::string>::iterator it;
			fragment.ranges.clear();
			for(it = sranges.begin(); it != sranges.end(); it++) {
				uint64 left, right;
				if((sscanf(it->c_str(), "%llu-%llu", &left, &right) == 2) 
								&& left < right) 
				{	
//					std::cout << "Adding range: " << left << "-" << right << std::endl;
					fragment.ranges[left] = right;
				}
			}
		}
		
		if(i->find("Alt-Location: ") == 0) {
			std::string str_locs = i->substr(14);
			std::vector<std::string> locs;
			SplitStr(str_locs, locs, ", ");
			
			std::vector<std::string>::iterator it_loc;
			for(it_loc = locs.begin(); it_loc != locs.end(); it_loc++) {
				//yeah it's pretty dumb now
				size_t pos_begin = it_loc->find("http://");
				size_t pos_uri = it_loc->find("/uri-res/N2R?urn:sha1:");
				if(pos_begin != 0 || pos_uri == std::string::npos)
					continue;
				
				std::string str_addr = it_loc->substr(7, pos_uri - 7);
				p_download->AddSource(address4(str_addr));
				
			
			}
			
		}
		
		if(i->find("X-PerHost:") == 0) {
			unsigned int n = 0;
			if (sscanf(i->c_str(), "X-PerHost: %d", &n) <= 0) {
				verb.fix << "Bad reply: " << *i << verb.flush;
				Terminate(ERROR);
				return CLOSED;
				//return -1;
			}
			
			//if host is not G2 and allows too much PerHost, we just losing onet Tic
			//by opening MAX connections
			if(n > 5) n = 5;
			
			p_download->SetHostMaxDownloaders(address, n);
		}
		
/*		if(i->find("X-Thex-URI: /gnutella/thex/v1?urn:tree:tiger/:") == 0) {
			int len_tag = 12;
			int len_prefix = 34;
			int len_ttr = 39;
			
			if(i->size() < len_tag + len_prefix + len_ttr) throw bad_reply(*i);
			int pos = i->find("depth");
			if(pos == std::string::npos) throw bad_reply(*i);
			
			url_tiger = i->substr(12, len_prefix + len_ttr);
			
			if(sscanf(i->c_str() + pos, "depth=%d", &tiger_depth) != 1) {
				std::cout << "BAD" << std::endl;
			}
			std::cout << "DEPTH: " << tiger_depth << std::endl;
			std::cout << "URL: " << url_tiger << std::endl;
		}
*/
		
		if(i->find("Retry-After:") == 0) {
				sscanf(i->c_str(), "Retry-After: %d", &retry_after);
		}
		if(i->find("Content-Length:") == 0) {
			//TODO first read Content-Length. Compare it against length member
			//if(reply_code == 200) {
				if(sscanf(i->c_str(), "Content-Length: %llu", &content_length) != 1) {
				//	std::cout << "CANT PARSE CONTENT LENGTH" << std::endl;
				}
				else {
				//	std::cout << "CONTENT LEN: " << length << std::endl;
				}
			//}
		}
		if(i->find("X-Queue:") == 0) {
			//std::cout << "QUEUES ARE NOT SUPPORTED" << std::endl;
			//throw bad_reply(*i);
			queued = time(0);
			status = QUEUED;
			UpdateQueue(*i);
		}
		
		if(i->find("Content-Range: bytes") == 0) {
			int64 left, right;
			if(sscanf(i->c_str(), "Content-Range: bytes%*c%llu-%llu/%llu", &left, &right, &total) < 3 || left >= right || total == 0){
				verb.fix << "Bad reply: " << *i << verb.flush;
				Terminate(ERROR);
				return CLOSED;
//				return -1;
			}
			
			send_offset = left;
			send_length = right - left + 1;
			if(content_length == 0) content_length = right - left + 1;
			//p_download->UpdateFileSize(total);
		}
	}
	switch (reply_code) {
		case 200: case 206: {
			if( (task == FILE) && (send_offset != fragment.Offset() || send_length != fragment.Length()) ){
				std::stringstream forcing_range, needed_range;
				forcing_range << send_offset << "-" << send_offset + send_length - 1;
				needed_range << fragment.Offset() << "-" << fragment.Offset() + fragment.Length() - 1;
				if(fragment.ForceRange(send_offset, send_offset + send_length - 1)) 
					verb.adv << "Downloader is forcing not requested (" << needed_range.str() << ") but needed range: " << forcing_range.str() << " Accepting." << verb.flush;
				else {
					verb.adv << "Downloader is forcing not requested range: " << forcing_range.str() << ". Terminating." << verb.flush;
					Terminate(ERROR);
//					return CLOSED; WARNING UNCOMMENT it
				}
				assert(0);
			}
			transfer_start = time(0);
			status = DATA;
			//std::cout << "GOOD " << send_offset << "-" << send_offset + send_length -1 <<"/" <<total << std::endl;
		}
		break;
		case 503:{
			if(task == FILE)
				fragment.Cancel();
			std::string str_busy = "Host " + AddrToStr(address) + " busy to upload.";
			if(queued) {
				status = QUEUED;
				str_busy += " Waiting in queue " + itos(queue.pos) + 
						" of " + itos(queue.total);
				verb.bas << str_busy << verb.flush;
			}
			else {
				verb.bas << str_busy << verb.flush;
				Terminate(BUSY);
				return CLOSED;
			}
		}
		break;
		default:
			Terminate(ERROR);
			return CLOSED;
	}
	
/*	if(reply_code == 206) {
		if(task == FILE) {
		 	if(offset != send_offset || length != send_length) {
				if(!p_download->IsRequiredRange(send_offset, send_length)) {
					verb.adv << "Host " << IpToStr(GetHostIp()) << 
							" wants to sent range that is not required" << verb.flush;
					return -1;
				}
				verb.adv << "Host " << IpToStr(GetHostIp()) <<
						" is sending not requested but required range" << verb.flush;
				offset = send_offset;
				length = send_length;*/
/*				std::cout << "Bad range. Need: " << offset << "-" << 
				offset + length - 1 << "   got: " <<
				send_offset << "-" << send_offset + send_length - 1 << std::endl;
				verb.Fixme("Bad reply: range");
				return -1;
				*/
/*			}
			verb.all << "Getting: " << itos64(offset) << "-" << itos64(offset + length - 1) << verb.flush;
		}
	}
*/	
	//if(reply_code == 206 && mytask.file_size != total)
	//	throw bad_reply("File size");
//	waiting_reply = false;
	reply_buf.clear();
	received_length = 0;
	return status;
	
}
//2QK6Y2Y3WEK7YRHOFV2OL36CX25FAN6Y
//2SGPUBHGJ3OGZCWWJWKE3MUAEHAWQANB
/*
GET /uri-res/N2R?urn:sha1:2SGPUBHGJ3OGZCWWJWKE3MUAEHAWQANB HTTP/1.1
Host: 192.168.1.3:6348
Connection: Keep-Alive
X-Features: g2/1.0
Range: bytes=0-131071
User-Agent: Shareaza 2.3.1.0
Listen-IP: 192.168.1.2:6348
X-Nick: Sav
X-Queue: 0.1
X-Content-URN: urn:sha1:2SGPUBHGJ3OGZCWWJWKE3MUAEHAWQANB
X-Content-URN: urn:md5:2978b506145684aee790ed57b541e7aa
	
HEAD /uri-res/N2R?urn:bitprint:54E3O63PRVRXSAZYF5UIGO5R6JCANDKL.BOK5MVAZRWC3W55TPSRRYC37QWYFCVKNV2JZ4HY HTTP/1.1
Host: 192.168.1.2:6249
User-Agent: ShareazaPlus 2.2.5.6 (RazaCB) 20080420
Listen-IP: 85.30.193.96:6348
Connection: Keep-Alive
X-Features: queue/0.1, chat/0.1, browse/1.0, fwalt/0.1, g2alt/0.1, g2/1.0
X-Content-URN: urn:bitprint:54E3O63PRVRXSAZYF5UIGO5R6JCANDKL.BOK5MVAZRWC3W55TPSRRYC37QWYFCVKNV2JZ4HY
X-Content-URN: urn:md5:1ff39d0e540815125e7d2891de77b96a

	*/

/*X-Thex-URI: /gnutella/thex/v1?urn:tree:tiger/:R3OY2PYQMNYKKE6JHEROZD7ZERSCKLHW5TQPPYQ&depth=9&ed2k=0;R3OY2PYQMNYKKE6JHEROZD7ZERSCKLHW5TQPPYQ
*/

bool Downloader::BeginRequest()
{
	//status = get_tiger ? TIGER : FILE;
	
	buffer.Clear();
	//std::cout << "GOT TASK in " << IpToStr(GetHostIp()) << std::endl;
	traf_manager.Register(this, SocketType::DOWNLOAD);

	
	std::string req_object;
	
	if(task == TIGER) 
		req_object = "/gnutella/tigertree/v3?urn:tree:tiger/:" + ttr.GetBase32();
	else {
		std::string str_hash;
		if(!p_download->GetSHA1().IsEmpty()) str_hash = p_download->GetSHA1().GetBase32();
		else if(!p_download->GetTTR().IsEmpty()) str_hash = p_download->GetTTR().GetBase32();
		else if(!p_download->GetED2K().IsEmpty()) str_hash = p_download->GetED2K().GetHex();
		else if(!p_download->GetMD5().IsEmpty()) str_hash = p_download->GetMD5().GetHex();

		req_object = "/uri-res/N2R?urn:sha1:" + str_hash;//p_download->GetSHA1().GetBase32();
	}
	
	
	std::string req;
	req += "GET " + req_object + " HTTP/1.1\r\n";
	req += "Host: " + AddrToStr(address) + "\r\n";
	req += "Connection: Keep-Alive\r\n";
	req += "X-Features: g2/1.0\r\n";
	req += "X-Queue: 0.1\r\n";
	if(task == TIGER) {
		req += "Accept: application/tigertree-breadthfirst\r\n";
		req += "Range: bytes=0-";
		req += "\r\n";
	} else if(task == FILE) {
		std::string srg = "Range: bytes=" + itos64(fragment.Offset()) + "-";
		if(fragment.Length()) srg += itos64(fragment.Offset() + fragment.Length() - 1);
		//std::cout << "LEN: " << fragment.Length() << std::endl;
		req += srg;
		req += "\r\n";
		//std::cout << "REQUESTING RANGE: " << srg << std::endl;
	}
	
	//req += "Accept: application/dime, application/tigertree-breadthfirst\r\n";
	//req += "Range: bytes=0-\r\n";
	req += "User-Agent: Sharelin 0.1.0\r\n";
	req += "Listen-IP: " + IpToStr(settings.net.listen_ip) + ":" + itos(settings.net.listen_port) + "\r\n";
	req += "X-Nick: " + settings.general.user_name + "\r\n";
	req += "\r\n";
	
	status = REPLY;
	//waiting_reply = true;
	//if(requested == TIGER) {
		//std::cout << "SENDING" << std::endl;
		//std::cout << req;
	//}
	chat = req;
	buffer.Clear();
	SendString(req);
	ModifyPollFlags(POLLIN);
//	mytask.current = 0;
	
	
	
}

bool Downloader::IsQueued()
{
	return queued;
}

void Downloader::Tic()
{
	if(GetAvrIn() <= GetMaxIn() && bw_limit ) {
		bw_limit = false;
		ModifyPollFlags(POLLIN);
	}
	
	if(queued) {
		 if(queued + queue.poll_min + 3 < time(0))  {
			last_time = time(0);
			queued = false;
			//idle = true;
			//p_download->OnIdleDownloader(this);
			status = IDLE;
		 }
	}
	else if(last_time + 20 < time(0)) {
		verb.bas << "Downloader stalled: " << IpToStr(GetHostIp()) << verb.flush;
		//p_download->Detach(this, ERROR);
		Terminate(TIMEOUT);
	}
	
	if(status == DATA) {
		//Client too slow. Approx 256 bytes / sec
		if(time(0) - transfer_start > 10 && received_length / (time(0) - transfer_start) < 256) 
			Terminate(SLOW);
	}
	
	
}

bool Downloader::IsDownloading()
{
	return true;
}

void Downloader::UpdateQueue(const std::string& str)
{
	//X-Queue: position=8,length=8,limit=2,pollMin=180,pollMax=480,id="Tous les fichiers"
	std::vector<std::string> params;
	SplitStr(str.substr(9), params, ","); 
	for(std::vector<std::string>::iterator i = params.begin(); i != params.end(); i++) {
		if(i->empty()) continue;
		sscanf(i->c_str(), "position=%d", &queue.pos);
		sscanf(i->c_str(), "length=%d", &queue.total);
		sscanf(i->c_str(), "pollMin=%d", &queue.poll_min);
		sscanf(i->c_str(), "pollMax=%d", &queue.poll_max);
	}
	
}

DownloaderInfo Downloader::GetInfo()
{
/*struct DownloaderInfo {
	enum {CONNECTING, CLOSED, TIGER, FILE};
	int task;
	int64 offset;
	int64 length;
	address4 address;
	bool downloading;
	bool requesting;
	int queue_pos;
	int avr_in, avr_out;
};
*/
	DownloaderInfo inf;
	
	if(IsConnecting()) inf.task = DownloaderInfo::CONNECTING;
	else if(IsClosed()) inf.task = DownloaderInfo::CLOSING;
	else if(task == TIGER) inf.task = DownloaderInfo::TIGER;
	else inf.task = DownloaderInfo::FILE;

	inf.offset = fragment.Offset();
	inf.length = fragment.Length();
	inf.address = address;
	
	if(queued) {
		inf.queue_pos = queue.pos;
		inf.queue_total = queue.total;
		inf.queue_name = queue.name;
	}	
	
	inf.avr_in = GetAvrIn();
	
	inf.pushed = pushed;
	
	return inf;
}

std::map<int64, int64> Downloader::GetRanges()
{
	return ranges;
}

/*
REPLY:
HTTP/1.1 206 OK
Server: Shareaza 2.3.1.0
Remote-IP: 85.30.193.96
Connection: Keep-Alive
Accept-Ranges: bytes
X-PerHost: 2
X-Nick: Luana
Content-Type: video/avi
Content-Length: 102400
Content-Range: bytes=8704000-8806399/66860280
X-Content-URN: urn:bitprint:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG.HEC2WDGR6DOTQ3OMICEXD5STSCYP3SWRKKGL4JY
X-Content-URN: urn:ed2khash:104318a7e332ea8e6cc6ad5ce8b05f66
X-Content-URN: urn:md5:ee3cb20a660465b6fe92ab06d48f5e48
X-Thex-URI: /gnutella/thex/v1?urn:tree:tiger/:HEC2WDGR6DOTQ3OMICEXD5STSCYP3SWRKKGL4JY&depth=9&ed2k=0;HEC2WDGR6DOTQ3OMICEXD5STSCYP3SWRKKGL4JY
X-Metadata-Path: /gnutella/metadata/v1?urn:tree:tiger/:HEC2WDGR6DOTQ3OMICEXD5STSCYP3SWRKKGL4JY
X-Available-Ranges: bytes 0-2359295,8126464-10485759,13631488-14155775,19398656-20185087,20447232-20971519,22020096-22806527,27262976-27787263,31457280-31719423,32505856-33554431,34078720-34603007,42991616-43778047,44040192-45088767,51380224-51904511,58195968-58720255,62914560-63963135,64487424-65011711,66060288-67108863
Alt-Location: http://90.0.38.70:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-09-30T18:53Z, http://90.40.43.234:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-09-30T18:52Z, http://189.78.140.183:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-09-30T18:51Z, http://201.37.99.159:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-09-30T18:53Z, http://201.42.198.237:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-09-30T18:50Z
[22:56:10] Hub 69.244.179.92:6346 has acknowledged search operation


REPLY:
HTTP/1.1 206 OK
Server: Shareaza 2.3.1.0
Remote-IP: 85.30.193.96
Connection: Keep-Alive
Accept-Ranges: bytes
X-PerHost: 2
X-Nick: Luana
Content-Type: video/avi
Content-Length: 102400
Content-Range: bytes=10035200-10137599/66860280
X-Content-URN: urn:bitprint:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG.HEC2WDGR6DOTQ3OMICEXD5STSCYP3SWRKKGL4JY
X-Content-URN: urn:ed2khash:104318a7e332ea8e6cc6ad5ce8b05f66
X-Content-URN: urn:md5:ee3cb20a660465b6fe92ab06d48f5e48
X-Thex-URI: /gnutella/thex/v1?urn:tree:tiger/:HEC2WDGR6DOTQ3OMICEXD5STSCYP3SWRKKGL4JY&depth=9&ed2k=0;HEC2WDGR6DOTQ3OMICEXD5STSCYP3SWRKKGL4JY
X-Metadata-Path: /gnutella/metadata/v1?urn:tree:tiger/:HEC2WDGR6DOTQ3OMICEXD5STSCYP3SWRKKGL4JY
X-Available-Ranges: bytes 0-2359295,8126464-10485759,13631488-14155775,19398656-20185087,20447232-20971519,22020096-22806527,27262976-27787263,31457280-31719423,32505856-33554431,34078720-34603007,42991616-43778047,44040192-45088767,51380224-51904511,58195968-58720255,62914560-63963135,64487424-65011711,66060288-67108863
Alt-Location: http://90.0.38.70:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-09-30T18:53Z, http://90.40.43.234:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-09-30T18:52Z, http://189.78.140.183:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-09-30T18:51Z, http://201.37.99.159:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-09-30T18:53Z, http://201.42.198.237:6346/uri-res/N2R?urn:sha1:Y5GDCJNZMNNJKFNOLPPLAL5O2ICL7IAG 2008-09-30T18:50Z

HTTP/1.1 503 Range Temporarily Unavailable
Server: Shareaza 2.3.1.0
Remote-IP: 85.30.193.96
Connection: Keep-Alive
Accept-Ranges: bytes
X-PerHost: 4
X-Nick: proprietaire
X-Content-URN: urn:bitprint:ITCNNWUTU7OCKR36LLVGPEZCL4CLKHHI.XDZBZHT5ZNMQU5JP77CPF7FRPMWZNADK3AZBHDA
X-Content-URN: urn:ed2khash:71708bd43606d30b2dc5bd2c7bf1422e
X-Content-URN: urn:md5:6a9a65ada20a9ad4a6a1ed82d60a1d04
X-Metadata-Path: /gnutella/metadata/v1?urn:tree:tiger/:XDZBZHT5ZNMQU5JP77CPF7FRPMWZNADK3AZBHDA
X-Available-Ranges: bytes 0-70079,1249728-1290607,2803712-2821882
Alt-Location: http://71.205.227.81:6346/uri-res/N2R?urn:sha1:ITCNNWUTU7OCKR36LLVGPEZCL4CLKHHI 2008-10-03T09:13Z
Content-Length: 0


*/
//318816256:18446744073390735360   0:0
