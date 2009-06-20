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
#include <assert.h>
#include "asyncsocket.h"
#include "gatekeeper.h"
#include "settings.h"
#include "downloadmanager.h"
#include "uploadmanager.h"
#include "verbose.h"

const uint MAX_CONNECTIONS = 50;

extern Settings settings;
extern UploadManager upload_manager;
extern DownloadManager download_manager;

class Speaker: public AsyncSocket {
	friend class Gatekeeper;
	int32 start_time;
	Gatekeeper* p_gk;
	GUID guid;
	bool push;
	
protected:
	void OnReceive();
	void OnConnect();
	
public:
	void Tic();
	Speaker(Gatekeeper* p);
};

Speaker::Speaker(Gatekeeper* p): p_gk(p)
{
	start_time = time(0);
}

void Speaker::Tic()
{
	if(start_time + 10 < time(0) && !IsClosed())
		Close();
}

void Speaker::OnConnect()
{
	assert(push);
	std::string giv_str = "GIV 0:" + BinToHex(guid.bytes, 16) + "/\r\n";
	SendString(giv_str);
}

void Speaker::OnReceive()
{
	char buf[1024];
	
	int n = Peek(buf, 1024);
	
	if(n < 5) {
		Close();
		return;
	}
	
	if(strncmp(buf, "GIV ", 4) == 0) {
		std::string str(buf, n);
		size_t pos = str.find(":");
		if(pos != std::string::npos && pos + 1 + 16 * 2 <= str.size()) {
			verb.bas << "Indirect connection established from " + IpToStr(GetHostIp()) << verb.flush;
			Receive(buf, n);
			GUID guid;
			HexToBin(str.substr(pos + 1, 16 * 2), guid.bytes);
			p_gk->OnGIV(guid, this);
		}
	}
	else if(strncmp(buf, "GET ", 4) == 0 ) {
		verb.bas << "Recieved GET request from " + IpToStr(GetHostIp()) << verb.flush;
		p_gk->OnGET(this);
	}
	else if(strncmp(buf, "HEAD ", 5) == 0) {
		verb.bas << "Recieved GET request from " + IpToStr(GetHostIp()) << verb.flush;
		p_gk->OnHEAD(this);
	}
//			std::string s = "HTTP/1.1 503 Too many uploaders\r\n\r\n";
	else {
		verb.bas << "Failed to parse request." << verb.flush;
		verb.bas << std::string(buf, n) << verb.flush;
	}
	
	Close(); //If request handlers haven't assigned this socket.

}

void Gatekeeper::OnHEAD(AsyncSocket* p_askt)
{
	upload_manager.HandleRequest(p_askt);
}

void Gatekeeper::OnGET(AsyncSocket* p_askt)
{
	upload_manager.HandleRequest(p_askt);
}

void Gatekeeper::OnGIV(GUID guid, AsyncSocket* p_askt)
{
	download_manager.HandleGIV(guid, p_askt);
}

void Gatekeeper::Connect(int32 ip, int16 port, GUID guid)
{
	//This function doesn't guarantee connection -- only tries to establish one.
	MLock lock(mx);
	if(speakers.size() < MAX_CONNECTIONS) {
		Speaker* p = new Speaker(this);
		p->guid = guid;
		p->push = true;
		p->Connect(ip, port);
		speakers.push_back(p);
	}
}

void Gatekeeper::Shutdown()
{
	Close();
	
	mx.Lock();
	std::vector<Speaker*> vec = speakers;
	mx.Unlock();
	
	for(uint i = 0; i < vec.size(); i++)
		vec[i]->Close();
}

	
void Gatekeeper::OnAccept(int skt)
{
	MLock lock(mx);
	if(speakers.size() < MAX_CONNECTIONS) {
		Speaker* p = new Speaker(this);
		p->Accept(skt);
		speakers.push_back(p);
		verb.bas << "Accepted incomming connection from " << IpToStr(p->GetHostIp()) << verb.flush;
	}
	else 
		DropConnection(skt);
}

void Gatekeeper::Tic()
{
	MLock lock(mx);
	for(std::vector<Speaker*>::iterator i = speakers.begin(); i != speakers.end();) {
		(*i)->Tic();
		if((*i)->IsClosed()) {
			delete *i;
			i = speakers.erase(i);
		}
		else 
			i++;
	}
}

Gatekeeper::Gatekeeper()
{
	
}

Gatekeeper::~Gatekeeper()
{
	Close();
}

bool Gatekeeper::Start()
{
	if( !Bind(settings.net.listen_port) ) {
		verb.bas << "Bind failed." << verb.flush;
		exit(1);
	}
	
	if( !Listen(5) ){
		verb.fix << "Listen failed." << verb.flush;
		exit(1);
	}
	
	return true; //it is temporary
}
