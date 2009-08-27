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

#ifndef TRANSCEIVER_H
#define TRANSCEIVER_H
#include "thread.h"
#include <string>
#include "types.h"
#include "trafmeter.h"
#include "period.h"

class G2Packet;
class NetManager;
const int MTU = 512;

//struct bad_packet {};
struct PacketHeader{
	PacketHeader(): compressed(false), acknowledge(false), sequence(0), part_number(0), total_parts(0) {}
	bool compressed;
	bool acknowledge;
	int sequence;
	uint8 part_number;
	uint8 total_parts;
};

struct PacketPart{
	PacketPart():p_data(0), size(0){}
	~PacketPart(){
		if(p_data) delete[] p_data;
		p_data = 0;
	}
	byte* p_data;
	int size;
};

class UdpPacket {
protected:
	std::vector <PacketPart> parts;
	uint8 total_parts;
	uint8 parts_counter;
	address4 sender_address;
	bool compressed;
	
public:
	uint32 created;
	bool IsCompleted();
	void BuildG2Packet(G2Packet& packet);
	address4 Address() const;
	//void AddPart(const byte* header, int buf, int len, const address4& address);
	void AddPart(const byte* buf, int len, uint number, const address4& address);
	UdpPacket(int n, bool deflate, const address4& address);
	UdpPacket(){}
	~UdpPacket();
};

struct DeparturePacket {
	DeparturePacket():p_data(0), data_size(0), sent_time(0) {}
	PacketHeader header;
	address4 address;
	byte* p_data;
	int data_size;
	uint32 sent_time;
};

struct PacketSequence {
	PacketSequence(uint16 seq, address4 addr): sequence(seq), address(addr) {}
	PacketSequence(): sequence(0) {};
	uint16 sequence;
	address4 address;
};

bool operator< (const PacketSequence& ps1, const PacketSequence& ps2); 

class ArrivalCache {
	friend class UdpTransceiver;
	std::map<PacketSequence, UdpPacket> cache;
public:
	bool GetG2Packet(G2Packet& g2packet, address4& address);
	void AddPart(const PacketHeader& header, const byte* buf, int len, const address4& address);
	void SweepOld();
};

class DepartureCache {
	friend class UdpTransceiver;
	std::vector <DeparturePacket> cache;
	Mutex mx;
public:
	int Size();
	int Get(byte* buf, address4& addr);
	void Acknowledge(const PacketHeader& header);
	void Add(const G2Packet& packet, const address4& addr);
	void Add(const PacketHeader& header, const byte* buf, int len, const address4& addr);
};
	
class UdpTransceiver: public TrafMeter{
	static void* start_Sender(void* p);
	static void* start_Receiver(void* p);
	void SenderLoop();
	void ReceiverLoop();
	pthread_t thread_sender;
	pthread_t thread_receiver;
	
	int skt;
	DepartureCache departure_cache;
	ArrivalCache arrival_cache;
	//UdpSender* p_sender;
	//void DispatchPacket(const UdpPacket&);
	NetManager* p_net;
	//void Loop();
public:
	void OnReceive(const byte* buf, int len, const address4& addr);
	void Send(const G2Packet& pk, const address4& addr);
	bool Start();
	UdpTransceiver(NetManager* p);
};

class RequestSenderUdp:public RequestSender{
	UdpTransceiver* p_transceiver;
	address4 address;
public:
	void Send(const G2Packet& pk);
	address4 Address();
	RequestSenderUdp(const address4& addr, UdpTransceiver* p);
};

/*



















struct SenderPacket{
	address4 address;
	unsigned int time_sent;
	GND_HEADER header;
	std::string payload;
};
class PacketPart{
	//GND_HEADER header;
	std::string payload;
	//bool acknowledge;
	//uint8 npart;
	public:
	PacketPart(){}
	PacketPart(char*, int);
};
class UdpPacket{
	//std::vector<UDPPacketPart> parts;
	
	std::map <uint8, std::string> parts;
	bool deflate;
	uint8 count;
	uint16 sequence;
	bool complete;
	address4 address;
	bool needs_acknowledge;
	public:
		address4 Address() const {return address;}
		void BuildPacket(Buffer*) const;
		bool Complete() const {return complete; }
		uint16 Sequence() const { return sequence; }
		void AddPart(uint8, std::string);
		UdpPacket(){complete = false;}
		UdpPacket(bool d, uint c):count(c),deflate(d){complete = false;}
		UdpPacket(const address4& addr, uint8 c):address(addr), count(c), complete(false){}
	
};
//class PacketPart{
//	uint8 number;
//	std::string data;
//};
struct PartHandler{
	uint16 sequence;
	uint8 number;
};
class CacheOut{
	std::map <uint16, UdpPacket> packets;
	public:
		
};
class CacheIncoming{
	
	
};
struct G2PacketUDP{
	address4 address;
	G2Packet packet;
};


struct SendQuery{
	char* data;
	int size;
};

class UdpTransceiver;

class UdpSender:public Thread, public Sleeper{
	int skt;
	//UdpTransceiver* p_handler;
	std::vector<SenderPacket> send_vec;
	void SendPackets();
	Mutex mutex_vec;	
			
public:
	void Acknowledge(const GND_HEADER&);
	int Send(const SenderPacket&);
	void Loop();
	void Send(const G2Packet&, const address4&);
	UdpSender(int);
};

*/
#endif //TRANSCEIVER_H
