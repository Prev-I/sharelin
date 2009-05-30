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

#include "errno.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <iostream>
#include <unistd.h>
#include <fcntl.h>
//#include <sys/select.h>
#include <vector>
#include "period.h"
#include <map>
#include "misc.h"
#include "assert.h"
#include <netdb.h>
#include "asyncsocket.h"

/**************************************************************
Idea and some code from Max Zaitsev's mutella. 
http://mutella.sourceforge.net/

Rewritten to add my own bugs =)

sav.
**************************************************************/


int GetError(int fd)
{
	int nError = 0;
	socklen_t nSize = sizeof(nError);
	getsockopt(fd, SOL_SOCKET,SO_ERROR,(char*)&nError,&nSize);
	return nError;
	
}

bool AsyncSocket::SetLastError()
{
	last_error = errno;
	return false;
}

bool AsyncSocket::RemoveBlocking()
{
	int opts;

	opts = fcntl(skt,F_GETFL);
	if (opts < 0) return SetLastError();
	opts = (opts | O_NONBLOCK);
	if (fcntl(skt,F_SETFL,opts) < 0) return SetLastError();
	return true;
}

AsyncSocket::AsyncSocket()
{
	connecting = false;
	accepting = false;
	skt = INVALID_SOCKET;
	last_error = errno;
	poll_flags = 0;
	time_polled = 0;
}

void AsyncSocket::Assign(AsyncSocket* p_askt)
{
	skt = p_askt->skt;
	AsyncSocket::Detach(p_askt);
	p_askt->skt = INVALID_SOCKET;
	host_ip = p_askt->host_ip;
	host_name = p_askt->host_name;
	poll_flags = p_askt->poll_flags;
	connecting = p_askt->connecting;
	accepting = p_askt->accepting;
	fail_time = p_askt->fail_time;
	last_error = p_askt->last_error;
	AsyncSocket::Attach(this);
}

bool AsyncSocket::IsClosed()
{
//	MLock lock(mx_close);
	return skt == INVALID_SOCKET;
}

void AsyncSocket::SendString(const std::string& str)
{
	if(!str.empty())
		Send(str.c_str(), str.size());
}

bool AsyncSocket::Connect(unsigned int ip, unsigned short port, int tm)
{
	if( !CreateSocket() ) return false;
	assert(skt != INVALID_SOCKET);

	sockaddr_in sa;
	sa.sin_family=AF_INET;
	sa.sin_port=htons(port);
	sa.sin_addr.s_addr=ip;
	host_ip = ip;
	connect(skt, (sockaddr *)&sa, sizeof(sa));
	
	connecting = true;
	if(tm > 0) fail_time = time(0) + tm;
	ModifyPollFlags(POLLOUT);
	return true;
}

void AsyncSocket::ModifyPollFlags(short fl_add, short fl_remove) 
{
	short old_flags = poll_flags;
	poll_flags |= fl_add;
	poll_flags &= ~fl_remove;
	
	if(poll_flags != old_flags) SetDirty();
}

std::string AsyncSocket::GetHostName() const
{	
	return host_name;
}

uint32 AsyncSocket::GetHostIp() const
{
	return host_ip;
}

bool AsyncSocket::IsHup() {
	char c;
	int n = recv(skt, &c, 1, MSG_PEEK);
	if( n == 0 ) {
		last_error = 0;
		return true;
	}
	if( n < 0 ) { 
		last_error = errno;
		return true;
	}
	return false;
}

int AsyncSocket::Receive(void* buf, int len)
{
	int n = recv(skt, buf, len, 0);
	if(n < 0) SetLastError();
	if(n > 0) TakeIn(n);
	assert(n != 0);
	return n;
}

int AsyncSocket::Peek(void* buf, int len)
{
	int n = recv(skt, buf, len, MSG_PEEK);
	if(n > 0) TakeIn(n);
	if(n < 0) SetLastError();
	assert(n != 0);
	return n;
}


bool AsyncSocket::CreateSocket() {
	assert(skt == INVALID_SOCKET);

	if((skt=socket(PF_INET, SOCK_STREAM, 0))<0) {
		last_error = errno;
		return false;
	}
	
	if(!RemoveBlocking()) return false;
	
	int reuse_addr = 1;
	setsockopt(skt, SOL_SOCKET, SO_REUSEADDR, &reuse_addr, sizeof(reuse_addr));
	poll_flags = 0;
//	ModifyPollFlags(POLLERR|POLLHUP|POLLNVAL);
	AsyncSocket::Attach(this);
	return true;
}

bool AsyncSocket::Accept(int sock)
{
	sockaddr_in sa;
	int sin_size = sizeof(sockaddr_in);
	skt = accept(sock, (struct sockaddr *) &sa, (socklen_t*)&sin_size);
	
	if(skt == -1) return SetLastError();
	
	if( !RemoveBlocking() ) return false;
	host_ip = sa.sin_addr.s_addr;
	ModifyPollFlags(POLLIN);
	AsyncSocket::Attach(this);
	return true;
}

bool AsyncSocket::IsConnecting() const 
{
	return connecting;
}

uint32 AsyncSocket::LastActivity() const 
{
	return time_polled;
}

int AsyncSocket::Send(const void* buf, int len)
{
	int n = send(skt, buf, len, 0);
	assert(n != 0);
	if( n < 0 ) SetLastError();
	if(n > 0) TakeOut(n);
	return n;
}

int AsyncSocket::GetLastError() const
{
	return last_error;
}


bool AsyncSocket::Bind(int port)
{
	if( ! CreateSocket() ) return false;
	char hostname[128];
	gethostname(hostname, 128);
	struct hostent* he;
	he = gethostbyname(hostname);
	if(he) host_name = std::string(hostname);
	else host_name = std::string();
	
	struct sockaddr_in sa;
	sa.sin_family=AF_INET;
	sa.sin_port=htons(port);
	sa.sin_addr.s_addr = INADDR_ANY;
	
	if(0 != bind(skt, (struct sockaddr *) &(sa), sizeof(sa))) {
		last_error = errno;
		return false;
	}
	host_ip = sa.sin_addr.s_addr;
	return true;
	
}

bool AsyncSocket::Listen(int max)
{
	
	if(0 == listen(skt, max))
		accepting = true;
	else {
		last_error = errno;
		return false;
	}
	ModifyPollFlags(POLLIN);
	return true;
	
}

typedef std::map<int, AsyncSocket*> SocketMap;
static SocketMap sockmap;
static pthread_t core_thread;
static Mutex mx_sockmap;
static Mutex mx_dirty;
static Mutex static_mx_asocket;
static bool core_started = false;
static bool dirty;
static const AsyncSocket* p_current_socket = 0;

AsyncSocket::~AsyncSocket()
{
	if(skt != INVALID_SOCKET) 
		Close();
	
	/*
	Don't know if there is a problem. In fact i didn't ever encounter it. Close can be 
	called from thread other than AsyncSocket's. So it is possible (i think) that
	AsyncSocket's thread now is in event handler. If there will
	object deletion after closing socket the crash could happen.(Again, never seen it, 
	but fear of it). Don't know the good way to handle it. So we just check what thread
	wants to close socket. If AsyncSocket's, no mutex locking because after returning
	from handler event there is checking of valid pointer. If this is other thread, than we
	lock mx_inuse and wait until event handling is over.
	Andrey.
	*/
		
	/*
	Encountered some problems with that. In fact, i don't think that this is good
	solution. It should be rewritten. The potential problem is: if some class lockes it's
	mutex (mx) and deletes this socket when socket is in event handling and calls some function of
	locked class wich wants to lock class, we will get deadlock.
	
	I want Close() to guarantee that we are not in event handler or at least that it is
	safe do call delete:
	p_socket_derived_class->Close();
	delete p_socket_derived_class; <-- This must be safe.
	Andrey.
	*/
	
	if(core_thread != pthread_self() && p_current_socket == this)
		MLock lock(static_mx_asocket);
}

void AsyncSocket::Close() 
{
	MLock lock(mx_close);
	connecting = false;
	accepting = false;
	if(skt != INVALID_SOCKET) {
		AsyncSocket::Detach(this);
		close(skt);
		
		skt = INVALID_SOCKET;
	}

}

void AsyncSocket::SetDirty()
{
	MLock lock(mx_dirty);
	dirty = true;
}

void AsyncSocket::Detach(AsyncSocket* p_askt)
{
	assert(p_askt->skt != INVALID_SOCKET);
	MLock lock(mx_sockmap);
	sockmap.erase(p_askt->skt);
	SetDirty();
}

void AsyncSocket::Attach(AsyncSocket* p_askt)
{
	if(!core_started) StartCore();
	
	assert(p_askt->skt != INVALID_SOCKET);
	MLock lock(mx_sockmap);
	sockmap[p_askt->skt] = p_askt;
	SetDirty();
}

AsyncSocket* AsyncSocket::GetSockPtr(int sock)
{
	MLock lock(mx_sockmap);
	SocketMap::iterator i = sockmap.find(sock);
	if(i == sockmap.end()) return 0;
	return i->second;
}

void AsyncSocket::StartCore()
{
	pthread_create(&core_thread, 0, &AsyncSocket::CoreLoop, 0);
	core_started = true;
}

void AsyncSocket::CloseWithEvent(int sock, AsyncSocket* p_askt, int err)
{
	//assert(p_askt->skt != INVALID_SOCKET);
	p_askt->OnClose(err);
	if(p_askt != GetSockPtr(sock)) return;
	p_askt->Close();

}

void* AsyncSocket::CoreLoop(void* p)
{
	pollfd* p_fds = 0;
	int fds_size;
	dirty = true;
//	Period activity(30000);
	for(;;) {
		mx_sockmap.Lock();
/*		if(activity.Set() && 0) {
			std::cout << "Socket watch: " << std::endl;
			for(SocketMap::iterator i = sockmap.begin(); i != sockmap.end(); i++) 
				std::cout << IpToStr(i->second->GetHostIp()) << " ";
			std::cout << std::endl << std::endl;
		}
*/		
		if(dirty) {
			mx_dirty.Lock();
			std::vector <AsyncSocket*> vec_poll;
			for(SocketMap::iterator i = sockmap.begin(); i != sockmap.end(); i++) {
				if(i->second->poll_flags)
					vec_poll.push_back(i->second);
			}
			
			fds_size = vec_poll.size();
			
			if(fds_size == 0) {
				mx_dirty.Unlock();
				mx_sockmap.Unlock();
				usleep(1000);
				continue;
			}
			
			if(p_fds) delete[] p_fds;
			p_fds = new pollfd[vec_poll.size()];
			
			for(uint i = 0; i < vec_poll.size(); i++) {
				assert(vec_poll[i]->skt != INVALID_SOCKET);
				p_fds[i].fd = vec_poll[i]->skt;
				p_fds[i].events = vec_poll[i]->poll_flags;
			}
			dirty = false;
			mx_dirty.Unlock();
			
		}
		mx_sockmap.Unlock();
		int poll_result = poll(p_fds, fds_size, 10);
		//int last_error = errno;
		if(poll_result < 0) {
			if(errno == EINTR)
				break;
			else {
				std::cout << "AsyncSocket::poll() error: " << errno << std::endl;
				exit(errno);
			}
		}
		
		for(int i = 0; i < fds_size; i++) {
			
			int fd = p_fds[i].fd;
			AsyncSocket* p_askt = GetSockPtr(fd);
			p_current_socket = p_askt;
			if(p_askt == 0) continue;
			
			///MLock lock(p_askt->mx_inuse);
			MLock lock(static_mx_asocket);
			
			if(p_askt->connecting && p_askt->fail_time && (uint(time(0)) > p_askt->fail_time)){
				CloseWithEvent(fd, p_askt, 60);
				continue;
			}
			
			if(poll_result == 0 ) continue;
			short revents = p_fds[i].revents;
			
			if( revents && (p_askt = GetSockPtr(fd)) ) 
				p_askt->time_polled = time(0);
			
			if( (revents & POLLHUP) && (p_askt->poll_flags & POLLHUP) ) {
				CloseWithEvent(fd, p_askt, GetError(p_askt->skt));
				continue;
			}
			
   			if( (revents & (POLLERR|POLLNVAL)) ) {
				CloseWithEvent(fd, p_askt, 0);
				continue;
   			}
			
			if( (revents & POLLIN) && (p_askt->poll_flags & POLLIN) ) {
				if(p_askt->accepting){
					p_askt->OnAccept(p_askt->skt);
				}
				else {
					if( p_askt->IsHup() ) { 
						CloseWithEvent(fd, p_askt, 0);
					}
					else p_askt->OnReceive();
				}
				if(p_askt != GetSockPtr(fd)) continue;
			}
			if( (revents & POLLOUT) && (p_askt->poll_flags & POLLOUT) ) {
				if(int n = GetError(p_askt->skt)) {
					CloseWithEvent(fd, p_askt, n);
					continue;
				}
				if(p_askt->connecting) {
					p_askt->connecting = false;
				//GetError(p_askt->skt);
					p_askt->ModifyPollFlags(POLLIN, POLLOUT);
					p_askt->OnConnect();
				
				}
				else
					p_askt->OnSend();
				
				if(p_askt != GetSockPtr(fd)) continue;
			}
			
			
		}
	}	
	return 0;
}

void AsyncSocket::OnReceive() 
{
};

void AsyncSocket::OnSend() 
{
};

void AsyncSocket::OnAccept(int) 
{
};

void AsyncSocket::OnClose(int) 
{
};

void AsyncSocket::OnConnect() 
{
};

void AsyncSocket::OnError(int) 
{
};

