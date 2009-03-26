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

#include "asyncsocket.h"
#include "misc.h"
#include "g2packet.h"
#include "verbose.h"
#include "packets.h"
#include "g2node.h"
#include "hubcache.h"
#include "lib.h"
#include "netmanager.h"
#include "searchmanager.h"
//#include "remotemanager.h"

extern Lib lib;
extern SearchManager search_manager;
extern HubCache hub_cache;
extern NodeInfo local_node_info;
//extern RemoteManager remote_manager;

bool ParseHub(std::string s, address4& addr, uint32& ts)
{
	//Example: 1.2.3.4:6346 2007-01-10T23:59Z
	int i = 0;
	int pos;
	if((pos = s.find(':')) == std::string::npos) return false; //no ':' ?
	
	uint32 ip = StrToIp(s.substr(0, pos));
	
	if (ip == 0) return false;
	
	i = pos + 1;
	if((pos = s.find(' ', i)) == std::string::npos) return false; //no space?
	
	std::string tmp = s.substr(i, pos - i);
	for(; i < pos; i++)
		if(!isdigit(s[i])) return false;
	
	uint16 port = atoi(tmp.c_str());
	
	addr.ip = ip;
	addr.port = port;
	//TODO timestamp parsing
	//ts = 10;
	return true;
	//for(; i < pos; i++)
	//	if(s[i] != '.' && !isdigit(s[i])) return false
	
	//int pos = 0;
	
}

void ExtractHubs(const std::string& s, std::vector<NodeInfo>& hubs)
{
	//std::cout << "Extracting hubs" << std::endl;
	std::vector<std::string> hubs_raw;
	//std::vector<NodeInfo> hubs;
	SplitStr(s, hubs_raw, ',');
	for(int i = 0; i < hubs_raw.size(); i++){
		address4 addr;
		uint32 ts;
		if(ParseHub(hubs_raw[i], addr, ts)){
			NodeInfo h;
			h.address = addr;
			h.timestamp = ts;
			hubs.push_back(h);
	//		std::cout << "Extracted hub: " << AddrToStr(addr) << std::endl;
		}
	}
	
}

int G2Node::PacketSize()
{

	G2Header header;
	if( ReadHeader(buffer.Get(), buffer.Size(), header) ) {
		if(header.packet_size <= buffer.Size()) 
			return header.packet_size;
	}
	return 0;
}

bool G2Node::HandleG2(){
	if(int sz = PacketSize()) {
		G2Packet pk;
		try{
			ReadPacket(buffer.Get(), buffer.Size(), &pk);
		} catch(bad_packet packet_dump)
		{
			verb.bas << "Can't build packet from host " << IpToStr(info.address.ip) << verb.flush;//std::cout << "Can't construct packet: ";
			PrintDebug(packet_dump.dump);
			ForceDisconnect();
			//buffer.Pop(sz);
			return false;
		}
		buffer.Pop(sz);
		try{
			HandlePacket(pk);
		}catch(bad_packet){
			verb.adv << "Host " << IpToStr(Address().ip)  << " has sent a corrupted packet " << PacketName(pk.Type()) << verb.flush;
			pk.Show();
			ForceDisconnect();
		}
		
		return true;
	}
	return false;
	
	
}


void G2Node::HandlePacket(const G2Packet& pk)
{
	
	switch (pk.Type()){
//		case G2Packet::PI:
//			packet_PI pi(pk);
//			p_handler->OnPacket(pk, this);
		
		case G2_PACKET_LNI:
			{
				Packet_LNI lni(pk);
				info = lni;
				lni_time = time(0);
			}
			break;
		
		default:
			p_net->OnPacket(pk, this);
		
	}
	
}

bool G2Node::IsConnecting() const
{
	return AsyncSocket::IsConnecting();
}

bool G2Node::IsHandshaking() const 
{
	return handshake_state == START || handshake_state == WAIT_RESULT || handshake_state == CONFIRM_RESULT;
}

void G2Node::OnSend()
{
	MLock lock(mx_g2send);
	assert(g2send_queue.size()>0);
	//verb.Print("TCP << " + PacketName(g2send_queue.front().Type()) + " (" + AddrToStr(info.address) + ")", verb.DEV);
	byte* p_pack;
	int pack_size = g2send_queue.front().Pack(&p_pack);
	int n = AsyncSocket::Send(p_pack, pack_size);
	if(n <= 0) {
		verb.fix << "G2Node::OnSend, n <= 0" << verb.flush;
		ForceDisconnect();
	}
	delete[] p_pack;
	
	g2send_queue.pop();
	if(g2send_queue.size() == 0)
		AsyncSocket::ModifyPollFlags(0, POLLOUT);
	
	
	
}

void G2Node::Send(const G2Packet& pk)
{
	if(!g2mode) return;
	MLock lock(mx_g2send);
	g2send_queue.push(pk);
	AsyncSocket::ModifyPollFlags(POLLOUT);

}
int G2Node::Handshake()
{
	switch(handshake_state) {
		case START: {
			std::string s;
			s += "GNUTELLA CONNECT/0.6\r\n";
			s += "Listen-IP: " + IpToStr(local_node_info.address.ip) + ":" +
				itos(local_node_info.address.port) + "\r\n";
			s += "Remote-IP: " + IpToStr(GetHostIp())+ "\r\n";
			s += "User-Agent: " + std::string(sharelin_full_name) + "\r\n";
			s += "Accept: application/x-gnutella2\r\n";
			s += "X-Hub: False\r\n";
			s += "X-Hub-Needed: True\r\n";
			s += "X-Ultrapeer: False\r\n";
			//std::cout << "Send\n" << s << std::endl;
			handshake_state = WAIT_RESULT;
			s += "\r\n";
			if( AsyncSocket::Send((const byte*)s.c_str(), s.size()) < 1 ) 
				handshake_state = ERROR;
		}
		break;
		
		case WAIT_RESULT: {
			std::string reply;
			buffer.PopString(reply);
			if(reply.find("\r\n\r\n") == std::string::npos) return handshake_state;
			std::map<std::string, std::string> table;
			SplitParams(reply, table);
			if(table.find("Remote-IP") != table.end()) {
				std::string str_ip = table["Remote-IP"];
				if(!IsIP(str_ip.c_str())) return FAILED;
				local_node_info.address.ip = StrToIp(str_ip);
			}
			std::string first_line = reply.substr(0, reply.find("\r\n"));
			std::vector<std::string> header;
			SplitStr(first_line, header, ' ');
			
			if(header.size() < 2) {
				verb.bas << "Handshake with " << IpToStr(GetHostIp()) << 
						" failed. Unrecognized answer." << verb.flush;
				return FAILED;
			}
			if(header[0] != "GNUTELLA/0.6") {
				verb.bas << "Handshake with " << IpToStr(GetHostIp()) << 
						" failed. Unrecognized answer." << verb.flush;
				return FAILED;
			}
			
			if(header[1] != "200") {
				if(table.find("X-Try-Hubs") != table.end()) {
					std::vector<NodeInfo> hubs;
					ExtractHubs(table["X-Try-Hubs"], hubs);
					for(int i = 0; i < hubs.size(); i++)
						hub_cache.Add(hubs[i].address, hubs[i].timestamp);
				}
				
				verb.bas << "Handshake with " << IpToStr(GetHostIp()) << 
						" failed: " << first_line.substr(13) << verb.flush;
				handshake_state = FAILED;
			}
			else {
				std::string str;
				str += "GNUTELLA/0.6 200 OK\r\n";
				str += "Content-Type: application/x-gnutella2\r\n";
				str += "X-Ultrapeer: False\r\n\r\n";
				if(AsyncSocket::Send((const byte*)str.c_str(), str.size()) < 1)
					handshake_state = ERROR;
				else
					handshake_state = SUCCESS;
			}
		}
		break;
		default:
			assert(0);
		
	}
	return handshake_state;
}

void G2Node::OnConnect(){
	verb.bas << "Connected to " << IpToStr(GetHostIp()) << ". Handshaking." << verb.flush;
	//remote_manager.Update("ID = G2NODE EVENT = CONNECTED ADDRESS = " + 
	//		AddrToStr(Address()) + " ACTION = HANDSHAKING");
	handshake_state = START;
	state = NEGOTIATING;
	Handshake();
}

void G2Node::Connect(uint32 ip, uint16 port){
	assert(idle);
	assert(g2mode == false);
	assert(handshake_state == NONE);
	idle = false;
	verb.bas << "Connecting to: " << AddrToStr(address4(ip, port)) << verb.flush;
	state = CONNECTING;
	info.address = address4(ip, port);
	if( !AsyncSocket::Connect(ip, port, 10) ) {
		std::cout << "FIXME: G2Node::Connect() failed" << std::endl;
		Reset();
	}

	
}

void G2Node::Reset()
{
	MLock lock(mx_g2send); 
	if(g2mode) {
		hub_cache.RemoveGate(this);
	}
//		 p_sharelin->OnDisconnectedG2(this);
	handshake_state = NONE;
	state = IDLE;
	info = NodeInfo();
	idle = true; 
	buffer.Clear();
	qkey_time = 0;
	g2mode = false;
	while(!g2send_queue.empty())g2send_queue.pop();
	
}
void G2Node::ForceDisconnect() {
	verb.bas << "Closing connection to: " << IpToStr(GetHostIp()) << verb.flush;
	Close();
	Reset();
}

void G2Node::OnReceive(){
	byte buf[4096];
	int n = AsyncSocket::Receive(buf, 4096);
	assert(n != 0);
	if( n > 0 ) 
		buffer.Put(buf, n);
	else {
		verb.bas << "Error in socket" << verb.flush;
		Close();
		Reset();
		return;
	}
	
	if(g2mode) {
		while(HandleG2());
	}
	else {
		switch ( Handshake() ) {
			case SUCCESS:
				g2mode = true;
				lni_time = time(0);
				lib.UpdateQHT(this);
				search_manager.OnHub(this);
				verb.bas << "Succesfuly connected to: " << IpToStr(GetHostIp()) << verb.flush;
				break;
			
			case FAILED:
				ForceDisconnect();
				break;
			
			case ERROR:
				verb.bas << "Error during handshake with " << IpToStr(GetHostIp()) << verb.flush;
				ForceDisconnect();
				///p_sharelin->RemoveHub(info.address);
				break;
		}
	}
	if(buffer.Size() > 30 * 1024) {
		verb.adv << "Warning! Buffer overflow in connection " << IpToStr(GetHostIp()) << ". Terminating connection" << verb.flush;
		Close();
		Reset();
	}
}

void G2Node::Tic()
{
	if( g2mode && (lni_time + 2 * 60 < time(0)) ) {//TODO make it not so rude
		verb.bas << "Connection to host " << IpToStr(GetHostIp()) << " stalled. Closing." << verb.flush;
		ForceDisconnect();
	}
	
	if(!g2mode && create_time + 10 < time(0)) {
		verb.bas << "Handshake with " << IpToStr(GetHostIp()) << " stalled. Closing." << verb.flush;
		ForceDisconnect();
	}
		
/*	if( g2mode && (qkey_time + 60 * 60 < time(0)) ) {
		FIXME("Sending QKR to " + AddrToStr(info.address));
		Packet_QKR qkr;
		Send(G2Packet(&qkr));
		qkey_time = time(0) - 59 * 60 - 50; //don't bother host for 10 seconds
	}*/
	
}

NodeType G2Node::Type() const
{
	return HUB;
}

bool G2Node::IsG2Mode() const
{
	return g2mode;
};

void G2Node::OnClose(int err)
{
	std::string str_ip = IpToStr(GetHostIp());
	if(err) hub_cache.Remove(info.address);
	switch (err) {
		case 0: 
			verb.bas << "Host " << str_ip << " has disconnected" << verb.flush;
			break;
		
		case 60:
			if( IsConnecting() ) {
				verb.adv << "Timeout during connect to " << str_ip << verb.flush;
			}
			break;
		
		case 61:
			verb.bas << "Host " << str_ip << " has refused connection" << verb.flush;
			break;
		
		default:
			verb.bas << "Connection to host " << str_ip << " closed with unknown reason: " << itos(err) << verb.flush;
	}
	
	Reset();
	
}
NodeInfo G2Node::Info() const{
	//MLock lock(mx_info);
	return info;
}

G2Node::G2Node(NetManager* p, address4 addr){
	p_net = p;
	state = IDLE;
	Reset();
	Connect(addr.ip, addr.port);
	create_time = time(0);
}
bool G2Node::Idle(){
	return idle;
}
address4 G2Node::Address(){
	return info.address;
}
