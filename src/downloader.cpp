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
#include <boost/algorithm/string.hpp>

extern Settings settings;
extern TrafManager traf_manager;

const uint64 DEFAULT_LENGTH = 128 * 1024;

int Downloader::instance_count = 0;

address4 Downloader::Address() 
{
	return address_;
}

int Downloader::Count()
{
	return instance_count;
}

Downloader::~Downloader()
{
	instance_count--;
	traf_manager.Erase(this);
	CancelPart();
	if(!IsClosed())
		Close();
}

void Downloader::Reset()
{
}

Downloader::Downloader(Download* p, const address4& addr, const std::string& uri)
{
	++instance_count;
	
//	queue_pos = 		0;
	received_total_ = 	0;
	retry_after_ =		0;
	offset_ = 		0;
	transfer_start_ = 	0;
	length_ = 		0;
	pushed_ =		false;
	bw_limit_ = 		false;
	queued_ =			false;
	
	last_time_ = time(0);
	address_ = addr;
	download_ = p;
	file_uri_ = uri;
	SetMaxIn(1024);
	traf_manager.Register(this, SocketType::UNMANAGED);
	
	status_ = INIT;
}

void Downloader::Assign(AsyncSocket* p)
{
	AsyncSocket::Assign(p);
	status_ = IDLE;
	pushed_ = true;
	RequestSomething();
}

void Downloader::Connect()
{
	AsyncSocket::Connect(address_.ip, address_.port, 5);
	status_ = CONNECT;
}

void Downloader::OnClose(int err)
{
	if(err == 60) 
		close_reason_ = CONNECT_TIMEOUT;
	else 
		close_reason_ = ERROR;
}

void Downloader::OnConnect()
{
	verb.bas << "Downloader connected: " + AddrToStr(address_) << verb.flush;
	status_ = IDLE;
	RequestSomething();
}

void Downloader::RequestSomething()
{
	const time_t transferTime = time(0) - transfer_start_;
	uint64 maxLength = std::max(DEFAULT_LENGTH, length_);
	if(transferTime < 48)
		maxLength *= 2;
	if(transferTime > 2 * 48 && maxLength > DEFAULT_LENGTH)
		maxLength /= 2;
		
	offset_ = length_ = received_ = 0;
	buffer_.Clear();
	traf_manager.Register(this, SocketType::DOWNLOAD);

	std::string req;
	if(!tiger_uri_.empty() && download_->NeedTigerTree())
	{
		req += "GET " + tiger_uri_ + " HTTP/1.1\r\n";
		req += "Accept: application/tigertree-breadthfirst\r\n";
		req += "Range: bytes=0-\r\n";
		task_ = TIGER;
	}
	else
	{
		if(download_->GetFileMap()->GetEmptyPart(offset_, length_, maxLength, ranges_))
		{
			req += "GET " + file_uri_ + " HTTP/1.1\r\n";
			std::string srg = "Range: bytes=" + ToString(offset_) + "-";
			if(length_) srg += ToString(offset_ + length_ - 1);
			req += srg + "\r\n";
			task_ = FILE;
		}
		else
		{
			Terminate(NOWORK);
			return;
		}
	}
	
	req += "Host: " + AddrToStr(address_) + "\r\n";
	req += "Connection: Keep-Alive\r\n";
	req += "X-Features: g2/1.0\r\n";
	req += "X-Queue: 0.1\r\n";
	req += "User-Agent: Sharelin 0.1.3\r\n"; //TODO when will i finally change it to const??
	req += "Listen-IP: " + IpToStr(settings.net.listen_ip) + ":" + ToString(settings.net.listen_port) + "\r\n";
	req += "X-Nick: " + settings.general.user_name + "\r\n";
	req += "\r\n";
	
	status_ = REPLY;
	chat_ = req;
	//std::cout << req << std::endl;
	SendString(req);
	ModifyPollFlags(POLLIN);
}

void Downloader::Terminate(close_reason_t reason)
{
	close_reason_ = reason;
	status_ = CLOSED;
	std::string str_reason;
	switch(reason) {
		case SLOW: str_reason = "transfer is too slow"; break;
		case BUSY: str_reason = "host is busy"; break;
		case ERROR: str_reason = "unknown error"; break;
		case NOFILE: str_reason = "host has no file"; break;
		case TIMEOUT: str_reason = "timeout"; break;
		case CONNECT_TIMEOUT: str_reason = "connection timed out"; break;
		case NOWORK: str_reason = "no work for me"; break;
	}
	
	if(received_total_) {
		verb.adv << "Terminating downloader " <<IpToStr(GetHostIp()) << " reason: " << str_reason << verb.flush;
	}
	
	AsyncSocket::Close();
}

int Downloader::CloseReason()
{
	return close_reason_;
}

int Downloader::Status()
{
	return status_;
}

void Downloader::OnData(const byte* p_buf, int len)
{	
	if(received_ + len > length_) 
	{
		verb.dev << "OnData: terminating downloader with error" << verb.flush;
		Terminate(ERROR);
		return;
	}
	
	if(task_ == TIGER) 
	{
		buffer_.Put(p_buf, len);
		received_ += len;
		if(received_ == length_) 
		{
			download_->OnTigerTree(buffer_.Get(), buffer_.Size());
			status_ = IDLE;
		}
	}
	else if(task_ == FILE) 
	{
		download_->OnFileContent(p_buf, offset_ + received_, len, total_);
		//download_->GetFileMap()->SetPresent(offset_ + received_, len, true);
		received_ += len;
		if(received_ == length_) 
		{
			download_->GetFileMap()->SetPresent(offset_, length_, true);
			status_ = IDLE;
		}
	}
	
	received_total_ += len;
	
	if(status_ == IDLE)
		RequestSomething();
}

void Downloader::OnReceive()
{
	last_time_ = time(0);
	char buf[1024];
	int n = Receive(buf, 1024);
	if(n <= 0) 
	{
		Terminate(ERROR);
		return;
	}
	
	if(GetAvrIn() > GetMaxIn()) 
	{
		bw_limit_ = true;
		ModifyPollFlags(0, POLLIN);
	}
	
	int data_offset = 0;
	
	if(status_ == REPLY) 
	{
		
		char* p = (char*)memmem(buf, n, "\r\n\r\n", 4);
		if(p == 0) 
		{
			reply_buf_ += std::string(buf, n);
			if(reply_buf_.size() > 100*1024) 
			{
				verb.dev << "Download buffer overflow. Closing." << verb.flush; 
				Terminate(ERROR);
			}
		} 
		else 
		{
			std::string::size_type len = 0;
			for(char* c = buf; c != p; c++) len++;
			std::string s(buf, n);
			assert(s.find("\r\n\r\n") == len);
			reply_buf_ += std::string(buf, len);
			data_offset = len + 4;
			ProcessReply(); 
		}
	}
	
	if(status_ == TRANSFER && data_offset < n) 
		OnData((byte*)buf + data_offset, n - data_offset);
	
}


void Downloader::ProcessReply()
{
	typedef std::vector<std::string> StringVector;
	StringVector lines;

	boost::replace_all(reply_buf_, "\r\n", "\n");
	boost::replace_all(reply_buf_, "\r", "\n");
	boost::split(lines, reply_buf_, boost::is_any_of("\n"));

	//chat_ += "\n\n" + reply_buf_;
	
	//std::cout << "\n\n\nCHAT: " << IpToStr(GetHostIp()) << std::endl << chat_ << std::endl;
	
	int reply_code;
	if(sscanf(lines[0].c_str(), "HTTP/1.1 %d", &reply_code) < 1) 
	{
		verb.fix << "Bad reply: " << lines[0] << verb.flush;
		Terminate(ERROR);
		return;
	}
	
	uint64 send_offset = 0, send_length = 0;
	total_ = 0;
	
	for(std::vector<std::string>::iterator i = lines.begin(); i != lines.end(); ++i) 
	{
		if(LeftMatch(*i, "X-Available-Ranges: bytes ")) 
		{
			ranges_.clear();
			
			typedef std::vector<std::string> StrVector;
			StrVector sranges;
			std::string tmp = i->substr(26);
			boost::split(sranges, tmp, boost::is_any_of(","));
			for(StrVector::iterator irange = sranges.begin(); irange != sranges.end(); ++irange) 
			{
				uint64 left, right;
				if((sscanf(irange->c_str(), "%llu-%llu", &left, &right) == 2)&& left < right) 
					ranges_.push_back(FileRange(left, right));
			}
		} 
		else if(LeftMatch(*i, "Alt-Location: "))
		{
			std::string str_locs = i->substr(14);
			std::vector<std::string> locs;
			SplitStr(str_locs, locs, ", ");
			
			std::vector<std::string>::iterator it_loc;
			for(it_loc = locs.begin(); it_loc != locs.end(); ++it_loc) {
				//yeah it's pretty dumb now
				size_t pos_begin = it_loc->find("http://");
				size_t pos_uri = it_loc->find("/uri-res/N2R?urn:sha1:");
				if(pos_begin != 0 || pos_uri == std::string::npos)
					continue;
				
				std::string str_addr = it_loc->substr(7, pos_uri - 7);
				download_->AddSource(str_addr);
			}
			
		} 
		else if(tiger_uri_.empty() && LeftMatch(*i, "X-Thex-URI")) 
		{
			//urn:tree:tiger/:HEC2WDGR6DOTQ3OMICEXD5STSCYP3SWRKKGL4JY
			std::string::size_type pos = i->find("urn:tree:tiger/:");
			if(pos != std::string::npos)
			{
				pos += 16;
				std::string hash;
				while(pos < i->size() && isalnum(i->at(pos)))
					hash.push_back(i->at(pos++));
				
				tiger_uri_ = "/gnutella/tigertree/v3?urn:tree:tiger/:" + hash;
			}
		} 
		else if(LeftMatch(*i, "X-PerHost:")) 
		{
			unsigned int n = 0;
			if (sscanf(i->c_str(), "X-PerHost: %d", &n) <= 0) 
			{
				verb.fix << "Bad reply: " << *i << verb.flush;
				Terminate(ERROR);
				return;
			}
			
			//if host is not G2 and allows too much PerHost, we just losing one Tic
			//by opening MAX connections
			if(n > 5) n = 5;
			download_->SetHostMaxDownloaders(address_, n);
		} 
		else if(LeftMatch(*i, "Retry-After:")) 
		{
				sscanf(i->c_str(), "Retry-After: %d", &retry_after_);
		} 
		else if(LeftMatch(*i, "Content-Length:")) 
		{
			if(sscanf(i->c_str(), "Content-Length: %llu", &send_length) != 1) 
			{
				Terminate(ERROR);
				return;
			}
			
		} 
		else if(LeftMatch(*i, "X-Queue:")) 
		{
			queued_ = time(0);
			status_ = QUEUED;
			UpdateQueue(*i);
		} 
		else if(LeftMatch(*i, "Content-Range: bytes")) 
		{
			int64 left, right;
			if(sscanf(i->c_str(), "Content-Range: bytes%*c%llu-%llu/%llu", &left, &right, &total_) < 3 || left > right || total_ == 0){
				verb.fix << "Bad reply: " << *i << verb.flush;
				Terminate(ERROR);
				return;
			}
			
			send_offset = left;
			send_length = right - left + 1;
			if(length_ == 0) length_ = send_length;
		}
	}
	
	switch (reply_code) 
	{
		case 200: case 206: 
		{
			if(task_ == FILE && (send_offset != offset_ || send_length != length_))
			{
				std::stringstream msg;
				msg << "Downloader is forcing not requested range: " << send_offset << "-" << send_offset + send_length - 1 << ".";
				CancelPart();
				offset_ = send_offset;
				length_ = send_length;
				if(download_->GetFileMap()->AllowEmptyPart(offset_, length_))
				{
					msg << " Accepting.";
					verb.adv << msg.str() << verb.flush;
				}
				else
				{
					offset_ = 0;
					length_ = 0;
					msg << " Rejecting.";
					verb.adv << msg.str() << verb.flush;
					Terminate(ERROR);
					return;
				}
			}
			offset_ = send_offset;
			length_ = send_length;
			transfer_start_ = time(0);
			status_ = TRANSFER;
		}
		break;
		case 503:
		{
			if(task_ == FILE)
				CancelPart();
			
			std::string str_busy = "Host " + AddrToStr(address_) + " busy to upload.";
			if(queued_) 
			{
				status_ = QUEUED;
				str_busy += " Waiting in queue " + ToString(queue_.pos) + " of " + ToString(queue_.total);
				verb.bas << str_busy << verb.flush;
			}
			else 
			{
				verb.bas << str_busy << verb.flush;
				Terminate(BUSY);
				return;
			}
		}
		break;
		default:
			verb.adv << IpToStr(GetHostIp()) << ": " << lines[0] << verb.flush;
			Terminate(NOFILE);
			return;
	}
/*	if(status_ == TRANSFER)
	{
		std::cout << "Donloader " << IpToStr(GetHostIp());
		std::cout << " task: " << (task_ == FILE ? "file" : "tiger") << " ";
		std::cout << offset_ << "-" << offset_ + length_ - 1 << " sl: " << send_length << std::endl;
	}
	*/
	reply_buf_.clear();
	received_ = 0;
}

void Downloader::CancelPart()
{
	if(length_ && task_ == FILE)
	{
		download_->GetFileMap()->SetPresent(offset_, length_, false);
		//download_->GetFileMap()->SetPresent(offset_ + received_, length_ - received_, false);
		offset_ = length_ = 0;
	}
}

void Downloader::Tic()
{
	if(GetAvrIn() <= GetMaxIn() && bw_limit_ ) 
	{
		bw_limit_ = false;
		ModifyPollFlags(POLLIN);
	}
	
	if(queued_) {
		 if(queued_ + queue_.poll_min + 3 < uint(time(0)))  
		 {
			last_time_ = time(0);
			queued_ = false;
			status_ = IDLE;
			RequestSomething();
		 }
	}
	else if(last_time_ + 20 < uint(time(0))) {
		verb.bas << "Downloader stalled: " << IpToStr(GetHostIp()) << verb.flush;
//		std::cout << offset_ << " " << length_ << " " << received_ << std::endl;
		Terminate(TIMEOUT);
	}
	
	if(status_ == TRANSFER) {
		//Client too slow. Approx 256 bytes / sec
		if(time(0) - transfer_start_ > 10 && received_ / (time(0) - transfer_start_) < 256) 
			Terminate(SLOW);
	}
	
	
}

void Downloader::UpdateQueue(const std::string& str)
{
	//X-Queue: position=8,length=8,limit=2,pollMin=180,pollMax=480,id="Tous les fichiers"
	std::vector<std::string> params;
	SplitStr(str.substr(9), params, ","); 
	for(std::vector<std::string>::iterator i = params.begin(); i != params.end(); i++) {
		if(i->empty()) continue;
		sscanf(i->c_str(), "position=%d", &queue_.pos);
		sscanf(i->c_str(), "length=%d", &queue_.total);
		sscanf(i->c_str(), "pollMin=%d", &queue_.poll_min);
		sscanf(i->c_str(), "pollMax=%d", &queue_.poll_max);
	}
	
}

DownloaderInfo Downloader::Info()
{
	DownloaderInfo inf;
	
	inf.task = task_;
	inf.status = status_;
	inf.offset = offset_;
	inf.length = length_;
	inf.address = address_;
	inf.received_total = received_total_;
	
	if(queued_) {
		inf.queue_pos = queue_.pos;
		inf.queue_total = queue_.total;
		inf.queue_name = queue_.name;
	}	
	
	inf.avr_in = GetAvrIn();
	
	inf.pushed = pushed_;
	
	return inf;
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
