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

#include "misc.h"
#include "uploader.h"
#include "statistics.h"
#include "trafmanager.h"
#include "lib.h"
#include "verbose.h"

extern Lib lib;
extern TrafManager traf_manager;
extern Settings settings;
extern Statistics statistics;

const char* msg_cant_parse = 		"HTTP/1.1 503 parse error";
const char* msg_no_file = 		"HTTP/1.1 404 file unavailable";
const char* msg_internal_error = 	"HTTP/1.1 503 internal error";
const char* msg_bad_range = 		"HTTP/1.1 503 bad range";
const char* msg_polling = 		"HTTP/1.1 503 polling too often";

/*Uploader::Uploader(Sharelin* p): active(false)
{
	p_sharelin = p;
	SetMaxOut(4*1024);
	uploaded_total = 0;
	last_time = time(0);
	queue_pos = 0;
	queue_size = 0;
	head = false;
	trafmgr.Register(this, SocketType::UNMANAGED);
	

}
*/

Uploader::Uploader(AsyncSocket* p_askt)
{
	active = false;
	SetMaxOut(4*1024);
	uploaded_total = 0;
	last_time = time(0);
	queue_pos = 0;
	queue_size = 0;
	head = false;
	AsyncSocket::Assign(p_askt);
	traf_manager.Register(this, SocketType::UNMANAGED);
	poll_time = 0;
}

void Uploader::Terminate()
{
	active = false;
	Close();
	
}

void Uploader::OnReceive()
{
	if(active)
	{
		std::cout << "FIXME: Uploader::OnReceive while active uploading" << std::endl;
		Close();
		return;
	}
	
	char buf[1024];
	int n = Receive((byte*)buf, 1024);
	//assert(n!=0);
	if(n <= 0) {
		std::cout << "FIXME: Uploader::OnReceive receive <= 0" << std::endl;
		Close();
		return;
	}
	str_buffer += std::string(buf, n);
	if(str_buffer.find("\r\n\r\n") == std::string::npos) {
		if (str_buffer.size() >= 10*1024) {
			verb.bas << "Warning! Buffer overflow in uploader " << IpToStr(GetHostIp()) << ". Terminating connection" << verb.flush;
			Close();
			return;
		}
	}
	
	try {
		if(strncmp(str_buffer.c_str(), "GET ", 4) == 0 || strncmp(str_buffer.c_str(), "HEAD ", 5) == 0) 
			OnRequest();
		else throw request_error(msg_cant_parse);
	}catch (request_error err)
	{
		verb.bas << "Refusing request from " << IpToStr(GetHostIp()) << ". Reason: " << err.msg << verb.flush;
		char s[100];
		strcpy(s, err.msg);
		strcat(s, "\r\n\r\n");
		Send(s, strlen(s));
		Close();
		return;
	}
	str_buffer = "";
	last_time = time(0);

}

void Uploader::ParseRequest()
{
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
	//std::cout << str_buffer << std::endl;
	head = ( strncmp(str_buffer.c_str(), "HEAD", 4) == 0 ); 
	
	std::string& s = str_buffer;
	std::string first_line = s.substr(0, s.find("\r\n"));
	
	std::string::size_type urn_pos = first_line.find("urn:");
	if(urn_pos == std::string::npos) throw request_error(msg_cant_parse);
	std::string::size_type prefix_end = first_line.find(":", urn_pos + 4);
	if(prefix_end == std::string::npos) throw request_error(msg_cant_parse);
	std::string::size_type hash_end = first_line.find(" ", prefix_end + 1);
	if(hash_end == std::string::npos) throw request_error(msg_cant_parse);
	std::string hash_prefix = first_line.substr(urn_pos + 4, prefix_end - 4 - urn_pos);
	std::string hash_str = first_line.substr(prefix_end + 1, hash_end - 1 - prefix_end);
	std::string urn = hash_prefix + ":" + hash_str;
	//FIXME("First line: " + first_line);
	//FIXME("Prefix: " + hash_prefix + "   hash: " + hash_str + "   len: " + itos(hash_str.size()));
	
	if( current_urn != urn ) {
		bool bfile = false;
		if(hash_prefix == "sha1") {
			HashSHA1 sha1;
			if(!sha1.SetFromBase32(hash_str.c_str())) throw request_error(msg_cant_parse);
			bfile = lib.RequestFile(sha1, lib_file);
		}
		else if(hash_prefix == "md5") {
			HashMD5 md5;
			if(!md5.SetFromHex(hash_str.c_str())) throw request_error(msg_cant_parse);
			bfile = lib.RequestFile(md5, lib_file);
		}
		else if(hash_prefix == "ed2k") {
			HashED2K ed2k;
			if(!ed2k.SetFromHex(hash_str.c_str())) throw request_error(msg_cant_parse);
			bfile = lib.RequestFile(ed2k, lib_file);
		}
		else if(hash_prefix == "ttr" || hash_prefix == "tiger") {
			HashTTR ttr;
			if(!ttr.SetFromBase32(hash_str.c_str())) throw request_error(msg_cant_parse);
			bfile = lib.RequestFile(ttr, lib_file);
		}
		else if(hash_prefix == "bp" || hash_prefix == "bitprint") {
			HashBP bp;
			if(!bp.SetFromBase32(hash_str.c_str())) throw request_error(msg_cant_parse);
			bfile = lib.RequestFile(bp, lib_file);
		}
		
		if( !bfile ) throw request_error(msg_cant_parse); //Pofig, will change it soon.
		
		current_urn = urn;
	}

	std::map <std::string, std::string> table;
	SplitParams(s, table);
	if(table.find("Listen-IP") != table.end()) {
		std::string sadr = Trim(table["Listen-IP"]);
		std::string::size_type pos = sadr.find(':');
		if(pos == std::string::npos) throw request_error(msg_cant_parse);
		std::string sip = sadr.substr(0, pos);
		std::string sport = sadr.substr(pos + 1);
		
		if(!IsIP(sip.c_str())) throw request_error(msg_cant_parse);
		address.ip = StrToIp(sadr);
		if(sscanf(sport.c_str(), "%hd", &address.port) <= 0) 
			throw request_error(msg_cant_parse);
	}
	if(table.find("Connection") != table.end())
		keep_alive = ToLower(Trim(table["Connection"])) == "keep-alive";
	
	if(table.find("X-Nick") != table.end()) 
		nick = Trim(table["X-Nick"]);
	
	if(!head) {
		if(table.find("Range") == table.end()) 
			throw request_error(msg_cant_parse);
		else{
			std::string tmp = ToLower(Trim(table["Range"]));
			std::string::size_type pos1 = tmp.find("bytes=");
			std::string::size_type pos2 = tmp.find("-", pos1);
			if(pos1 == std::string::npos || pos2 == std::string::npos) 
				throw request_error(msg_cant_parse);
			if(pos1 >= pos2) throw request_error(msg_cant_parse);
			pos1 += 6;
			pos2++;
			std::string str_left = tmp.substr(pos1, pos2 - pos1 - 1);
			std::string str_right = tmp.substr(pos2);
			if(str_right.empty()) str_right = "0";
			left = atoll(str_left.c_str());
			right = atoll(str_right.c_str());
		}
	}
}

bool Uploader::OnRequest()
{
	if(queue_pos && (poll_time + settings.net.poll_min > time(0)) ) {
		throw request_error(msg_polling);
	}
	last_time = time(0);
	
	ParseRequest();
//	const UploadQueue* p_queue = p_sharelin->GetUploadQueue();
//	queue_pos = p_queue->GetPos(this);
	if(!head && queue_pos) {
		SendString("HTTP/1.1 503 Busy Queued\r\n");
		SendGeneralInfo();
		
		char str_info[1000];
		sprintf(str_info, 
			"X-Queue: position=%d,length=%d,limit=%d,pollMin=%d,pollMax=%d,id=\"s\"\r\n",
   			queue_pos, queue_size, settings.net.max_uploads, 
      			settings.net.poll_min, settings.net.poll_max);
		SendString(str_info);
		SendString("Content-Length: 0\r\n\r\n");
		poll_time = time(0);
		return true;
				
	}

	//if( !p_sharelin->UploadRequest(sha1, lib_file) ) throw request_error(msg_no_file);
	
	/*std::cout << "SHOW" << std::endl;
	std::cout << "hash: " << hash_sha1.GetBase32() << std::endl;
	std::cout << "addr: " << IPv4ToStr(address) << std::endl;
	std::cout << "keep-alive: " << keep_alive << std::endl;
	std::cout << "left: " << left << std::endl;
	std::cout << "right: " << right << std::endl;
	std::cout << "nick: " << nick << std::endl;
	std::cout << "name: " << lib_item.FullName()<< std::endl;
	std::cout << "size: " << lib_item.Size() << std::endl;*/
	//std::cout << "sha1: " << std::sting(IPv4ToStr(cur_req.address) << std::endl;
//LibItem li;
	//std::cout << "name: " << cur_req.name << std::endl;
	//std::cout << "size: " << cur_req.file_size << std::endl;
	if(current_file_name != lib_file.fullname) {
		afile.Close();
		current_file_name.clear();
		//TODO put to queue
	}
	
	if(current_file_name.empty()) {
		if(!afile.Open(lib_file.fullname, AF_READ)){
			verb.fix << "Uploader cant open file " << lib_file.fullname << verb.flush;
			throw request_error(msg_internal_error);
		}
		current_file_name = lib_file.fullname;
	}
	
	if(head) {
		left = 0;
		right = (afile.Size() <= 128 * 1024) ? afile.Size() - 1 : 128 * 1024;
	}
	
	if(right == 0) right = afile.Size() - 1;
	
	//if file in lib and upfile are of different length && right < length
	if(afile.Size() != lib_file.size || right >= afile.Size() || left >= right) {
		//TODO message
		afile.Close();
		throw request_error(msg_bad_range);
	}
	
	afile.Seek(left);
	
	SendString("HTTP/1.1 206 OK\r\n");
	SendGeneralInfo();
	
	std::string reply;
	reply += "Content-Length: " + itos64(right - left + 1) + "\r\n";
	reply += "Content-Range: bytes=" + itos64(left)+"-" + 
			itos64(right) + "/" + itos64(afile.Size()) + "\r\n";
	reply += "\r\n";
	Send((const byte*)reply.c_str(), reply.size());
	if(!head) StartUpload();
	
	traf_manager.Register(this, SocketType::UPLOAD);

	return true;
}

void Uploader::SendGeneralInfo()
{
	std::string s; 
	s += "Server: Sharelin 0.1.0\r\n";
	s += "Remote-IP: " + IpToStr(AsyncSocket::GetHostIp())+"\r\n";
	if(keep_alive)
		s += "Connection: Keep-Alive\r\n";
	s += "Accept-Ranges: bytes\r\n";
	s += "X-PerHost: " + itos(settings.net.uploads_per_host) + "\r\n";
	s += "X-Nick: " + settings.general.user_name + "\r\n";
	s += "X-Features: gnutella2/\r\n";
	SendString(s);
}

void Uploader::Tic()
{
	MLock lock(mx);
	if( (GetCurOut() < GetMaxOut()) && bw_limit && active) {
		ModifyPollFlags(POLLOUT);
		bw_limit = false;
	}
	
	
//	if(queue_pos && (last_time + settings.net.poll_max < time(0)) ) {
	if(last_time + settings.net.poll_max < uint(time(0)) ) {
		verb.bas << "Uploader wait limit: " << IpToStr(GetHostIp()) << verb.flush;
		ModifyPollFlags(0, POLLOUT);
		Terminate();
		assert(IsClosed());
		return;
	}
	
/*	if(queue_pos == 0 && (last_time + 15 < time(0))) {
		verbose.Print("Uploader stalled: " + IpToStr(GetHostIp()));
		ModifyPollFlags(0, POLLOUT);
		Terminate();
		assert(IsClosed());
		return;
	}*/
}

void Uploader::StartUpload()
{
//	p_sharelin->AddToHistory(lib_file.Name(), GetHostIp());
	verb.bas << "Sending range: " << itos64(left) << "-" << itos64(right) << " " << 
			lib_file.RelativeName() << " to " << IpToStr(GetHostIp()) << verb.flush;
	active = true;
	bw_limit = false;
	AsyncSocket::ModifyPollFlags(POLLOUT);
	
}

void Uploader::OnSend()
{
	MLock lock(mx);
	last_time = time(0);
	const int bulk_size = 1024;
	assert(bulk_size);
	byte* p_bulk = new byte[bulk_size];
	int len = MIN(bulk_size, right - afile.Seek() + 1 );
	int n = afile.Read(p_bulk, len);
	//std::cout << "Left: " << left << " right: " << right << " seek: " << afile.Seek() << " len: " << len << " n: " << n << std::endl;
	if(n <= 0 ) {
		delete [] p_bulk;
		verb.fix << "OnSend() upfile.get <= 0" << verb.flush;
		active = false;
		Close();
		return;
	}
	n = Send(p_bulk, n);
	delete [] p_bulk;
	if(n <= 0) {
		verb.fix << "OnSend() send <= 0" << verb.flush;
		active = false;
		Close();
		return;
	}
	
	statistics.Uploaded(n);
	
	uploaded_total += n;
	if(afile.Seek() > right) {
		AsyncSocket::ModifyPollFlags(0, POLLOUT);
		traf_manager.Register(this, SocketType::UNMANAGED);
		active = false;
		if(!keep_alive) AsyncSocket::Close();
	}
	if(GetCurOut() >= GetMaxOut()) {
		AsyncSocket::ModifyPollFlags(0, POLLOUT);
		bw_limit = true;
	}
}

void Uploader::OnClose(int err)
{
	active = false;
}

UploadInfo Uploader::GetUploadInfo()
{
	UploadInfo inf;
	inf.file_name = lib_file.RelativeName();
	inf.size = uploaded_total;
	inf.ip = GetHostIp();
	inf.avr_in = GetAvrIn();
	inf.avr_out = GetAvrOut();
	inf.nick = nick;
	inf.queued = queue_pos;

	return inf;
}

void Uploader::SetQueuePos(int pos, int size)
{
	queue_pos = pos;
	queue_size = size;
}

Uploader::~Uploader()
{
	traf_manager.Erase(this);
}
