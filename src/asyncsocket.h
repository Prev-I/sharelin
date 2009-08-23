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

#ifndef ASYNCSOCKET_H
#define ASYNCSOCKET_H

#include <string>
#include "trafmeter.h"
#include <sys/poll.h>
#include <time.h>
#include "types.h"

/**************************************************************
Idea and some code from Max Zaitsev's mutella. 
http://mutella.sourceforge.net/

sav.
**************************************************************/

const int INVALID_SOCKET = -1;
const time_t NO_TIMEOUT = 0;
struct sock_error{
	sock_error(int r = 0){errnum = r;}
	int errnum;
};

class AsyncSocket: public TrafMeter
{
	static void* CoreLoop(void* p);
	static void StartCore();
	static void Detach(AsyncSocket* p_askt);
	static void Attach(AsyncSocket* p_askt);
	static AsyncSocket* GetSockPtr(int sock);
	static void CloseWithEvent(int sock, AsyncSocket* p_askt, int err);
	static void SetDirty();
	bool IsHup();
	bool RemoveBlocking();
	bool CreateSocket();
	bool SetLastError();
	bool Connect();
	bool InitConnect(uint32 ip, const std::string& name, uint16 port, time_t tm);
	
	std::string host_name;
	int skt;
	uint32 host_ip;
	uint16 port_;

	short poll_flags;
	bool connecting;
	bool accepting;
	bool resolving;
	time_t time_polled;
	int last_error;
	time_t fail_time;

protected:
	virtual void OnReceive();
	virtual void OnSend();
	virtual void OnAccept(int);
	virtual void OnClose(int);
	virtual void OnConnect();
	virtual void OnError(int);
	
public:
	bool IsConnecting() const;
	
	bool Connect(uint32 ip, uint16 port, time_t tm = 5);
	bool Connect(const std::string& name, uint16 port, time_t tm = 5);
	bool Bind(int port);
	bool Accept(int sock);
	bool Listen(int max);
	int Receive(void* buf, int len);
	int Peek(void* buf, int len);
	virtual int Send(const void* buf, int len);
	virtual void Close();
	virtual bool IsClosed();
	AsyncSocket();
	uint32 GetHostIp() const;
	int GetLastError() const;
	uint32 LastActivity() const;
	std::string GetHostName() const;
	void ModifyPollFlags(short fl_add, short fl_remove = 0);
	void Assign(AsyncSocket* p_askt);
	virtual void SendString(const std::string& str);
	
	virtual ~AsyncSocket();
};
#endif //ASYNCSOCKET
