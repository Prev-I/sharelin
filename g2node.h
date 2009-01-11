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

#ifndef G2NODE_H
#define G2NODE_H
#include "buffer.h"
#include <queue>
#include "asyncsocket.h"

class NetManager;

class G2Node: public AsyncSocket, public RequestSender{
	NetManager* p_net;
	std::queue<G2Packet> g2send_queue;
	Mutex mx_g2send;
	Buffer buffer;
	bool g2mode;
	bool idle;
	NodeInfo info;
	int handshake_state;
	bool accepted;
	time_t lni_time;
	time_t qkey_time;
	time_t create_time;
	
	enum handshake_flags {NONE, START, WAIT_RESULT, CONFIRM_RESULT, SUCCESS, FAILED, ERROR};
	
	void HandlePacket(const G2Packet& pk);
	int Handshake();
	int PacketSize();
	void Reset();
	bool HandleG2();
	

protected:
	void OnReceive();
	void OnClose(int err);
	void OnSend();


public:
	enum state_t {IDLE, G2, CONNECTING, NEGOTIATING, ACCEPTING} state;
	bool Idle();
	G2Node(NetManager* p, address4 addr);
	address4 Address();
	void Connect(uint32 ip, uint16 port);
	void OnConnect();
	void ForceDisconnect();
	void Send(const G2Packet& pk);
	bool IsG2Mode() const;
	bool IsConnecting() const;
	bool IsHandshaking() const;
	NodeInfo Info() const;
	NodeType Type() const;
	void Tic();

};

#endif //G2NODE
