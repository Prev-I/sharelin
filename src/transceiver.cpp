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

#include <errno.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include "buffer.h"
#include "g2packet.h"
#include "misc.h"
#include <iostream>
#include "netmanager.h"
#include "transceiver.h"
#include "settings.h"
#include "verbose.h"

extern Settings settings;
extern Verbose verb;

bool operator< (const PacketSequence& ps1, const PacketSequence& ps2)
{
	if(ps1.address != ps2.address) return ps1.address < ps2.address;
	return ps1.sequence < ps2.sequence;
}

bool UdpTransceiver::Start()
{
	verb.bas << "Starting UDP transceiver on port: " << ToString(settings.net.listen_port) << verb.flush;
	if((skt=socket(PF_INET, SOCK_DGRAM, 0))<0) return false;
	
	struct sockaddr_in sa;
	sa.sin_family=AF_INET;
	sa.sin_port=htons(settings.net.listen_port);
	sa.sin_addr.s_addr=htonl(INADDR_ANY);
	if(bind(skt, (struct sockaddr *) &sa, sizeof(sa))<0){
		std::cout << "Can't bing UDP socket" << std::endl;
		perror("bind");
		exit(1);
	}
	
	//5% bw for transceiver
	SetMaxIn(settings.net.max_bw_in * 0.05);
	SetMaxOut(settings.net.max_bw_out * 0.05);

	int r;
	//TODO: no need to use 2 threads
	r = pthread_create(&thread_sender, NULL, &start_Sender, this);
	r = pthread_create(&thread_receiver, NULL, &start_Receiver, this);
	//TODO error handling
	return true;
}

void* UdpTransceiver::start_Sender(void* p)
{
	//Trick to run non-static loop
	((UdpTransceiver*)p)->SenderLoop();
	return 0;
}

void* UdpTransceiver::start_Receiver(void* p)
{
	((UdpTransceiver*)p)->ReceiverLoop();
	return 0;
}

void UdpTransceiver::ReceiverLoop()
{
	verb.adv << "Thread " << pthread_self() << ": Transceiver reciever" << verb.flush;
	verb.bas << "UDP Receiver started" << verb.flush;
	//return;
	fd_set fds;
	const int BUFSIZE = 5000;
	char buf[BUFSIZE]; 
	Period period_clear;
	period_clear.SetSeconds(1); // 1 second
	
	timeval timeout;
	
	while(true){
		if(GetCurIn() > GetMaxIn()) {
		//	verb.Fixme("BW_IN limit in udp");
		}
		
		while(GetCurIn() > GetMaxIn()) usleep(100 * 1000);
		
		FD_ZERO(&fds);
		FD_SET(skt, &fds);
		
		timeout.tv_sec = 1;
		timeout.tv_usec = 0;
		int r = select(skt + 1, &fds, 0, 0, &timeout);
		
		if (r < 0 && errno != EBADF) {
			if(errno == EINTR)
				break;
			else {
				std::cout << "UdpTransceiver::select() error: " << errno << std::endl;
				exit(errno);
			}
		}
		
		if(FD_ISSET(skt, &fds)){
			struct sockaddr_in addr;
			int fromlen = sizeof(addr);
			int n = recvfrom(skt, buf, BUFSIZE, 0, (sockaddr*)&addr, 
					(socklen_t*)&fromlen);
			if(n > 0) TakeIn(n);
			if(n < 1){ 
				std::cout << "Error occured in udp receiver" << std::endl;
				continue;
			}
			
			//std::cout << "Got packet part:" << std::string(buf, n) << std::endl;
			address4 address(addr.sin_addr.s_addr, ntohs(addr.sin_port));
			OnReceive((byte*)buf, n, address);
		}
		//else std::cout << std::string(buf, n) << std::endl;
		if(period_clear.Set()) arrival_cache.SweepOld();
		
	}
}

void ArrivalCache::SweepOld()
{
	//Remove old fragments of not completed packet
	std::map<PacketSequence, UdpPacket>::iterator i;
	//std::cout << "SWEEPING" << std::endl;
	for(i = cache.begin(); i != cache.end();) {
		if(i->second.created + 15 < uint(time(0))) {
			std::map<PacketSequence, UdpPacket>::iterator next = i;
			next++;
			cache.erase(i);
			i = next;
		}
		else i++;
	}
}

bool DecodeHeader(const byte* buf, PacketHeader& header)
{
	if(strncmp((const char*)buf, "GND", 3) != 0) return false;
	buf += 3;
	
	if(*buf & 0x1) header.compressed = true;
	if(*buf & 0x2) header.acknowledge = true;
	buf++;
	
	memcpy(&header.sequence, buf, 2);
	buf+=2;
	
	header.part_number = *buf;
	buf++;

	header.total_parts = *buf;
	return true;

}

void UdpTransceiver::OnReceive(const byte* buf, int len, const address4& addr)
{
	if(len < 8) return;
	PacketHeader header;
	if( !DecodeHeader(buf, header) ) return;
	//std::cout << header.sequence << std::endl;
	//std::cout << header.compressed << std::endl;
	//std::cout << int(header.part_number) << std::endl;
	//std::cout << int(header.total_parts) << std::endl;
	//std::cout << "Decoded" << std::endl;
	if(len == 8 || header.total_parts == 0) { //this is an acknowledgement
		departure_cache.Acknowledge(header);
		return;
	}
	
	if(header.acknowledge && header.total_parts) { //we should send an acknowledge
		PacketHeader ack_header = header;
		ack_header.compressed = false;
		ack_header.acknowledge = false;
		ack_header.total_parts = 0;
		//byte ack[8];
		//memcpy(ack, buf, 8);
		//ack[3] = 0; //zero flags
		//ack[7] = 0; //zero count
		departure_cache.Add(ack_header, 0, 0, addr);
	}
	
	//if(header.compressed) {
	//	std::cout << "FIXME: compressed udp packet, dropping." << std::endl;
	//	return;
	//}
	
	try{
		arrival_cache.AddPart(header, buf + 8, len - 8, addr);
	}
	catch (bad_packet){
		std::cout <<"FIXME: bad packet exception" << std::endl;
		return;
	}
	
	//std::cout << "Preparing to Pass to sharelin" << std::endl;
	G2Packet pk;
	address4 sender_addr;
	if(arrival_cache.GetG2Packet(pk, sender_addr)) {
		//std::cout << arrival_cache.cache.size() << std::endl;
		//if(pk.Type() == G2_PACKET_QA)
		//	std::cout << PacketName(pk.Type()) << "  " << AddrToStr(sender_addr)<< std::endl;
		//if(pk.Type() == G2_PACKET_QKA)
		//	std::cout << PacketName(pk.Type()) << "  " << AddrToStr(sender_addr)<< std::endl;
		//if(pk.Type() == G2_PACKET_QH2)
		//	std::cout << PacketName(pk.Type()) << "  " << AddrToStr(sender_addr)<< std::endl;

		//little filter to prevent hosts from sending packets that we are unable to handle from UDP
		switch(pk.Type()) {
			case G2_PACKET_PI:
			case G2_PACKET_PO:
			case G2_PACKET_QH2: 
			case G2_PACKET_KHLR:
			case G2_PACKET_QA:
			case G2_PACKET_QKA:
			case G2_PACKET_QKR:
			case G2_PACKET_PUSH:
			case G2_PACKET_CRAWLR:
			{
				RequestSenderUdp sender(sender_addr, this);
				try{
					p_net->OnPacket(pk, &sender);
				}
				catch (bad_packet) {
					verb.fix << "Bad packet via UDP: " << NAME_TO_STRING(pk.Type()) << verb.flush;
					pk.Print();
				}
			}
			break;
			default:
				verb.fix << "Packet type " + NAME_TO_STRING(pk.Type()) << " via UDP. Dropped." << verb.flush;
		}
	}
}

void ArrivalCache::AddPart(const PacketHeader& header, const byte* buf, int len, const address4& address)
{
	PacketSequence sequence(header.sequence, address);
	std::map<PacketSequence, UdpPacket>::iterator i = cache.find(sequence);
	if(i == cache.end()) { //we should create this packet
		cache[sequence] = UdpPacket(header.total_parts, header.compressed, address);
		cache[sequence].created = time(0);
	}
	cache[sequence].AddPart(buf, len, header.part_number, address);
	//std::cout << "ARRIVAL: " << cache.size() << std::endl;
}

void UdpPacket::AddPart(const byte* buf, int len, uint number, const address4& address)
{
	number--;
	if(address != sender_address) return;
	if( parts[number].p_data ) return; //already have this part
	if(number > parts.size()) throw bad_packet();

	parts[number].p_data = new byte[len];
	parts[number].size = len;
	memcpy(parts[number].p_data, buf, len);
	
	parts_counter++;
}

bool UdpPacket::IsCompleted()
{
	//std::cout << int(parts_counter) << "   " << int(total_parts) << std::endl;
	return parts_counter == total_parts;
}

UdpPacket::UdpPacket(int n, bool deflate, const address4& address)
{
	total_parts = n;
	parts.resize(n);
	sender_address = address;
	parts_counter = 0;
	compressed = deflate;
//	for(int i = 0; i < parts.size(); i++) parts[i].p_data = 0;
}

UdpPacket::~UdpPacket()
{
	//for(int i = 0; i < parts.size(); i++) 
		//if(parts[i].p_data)
			//delete[] parts[i].p_data;
}

bool ArrivalCache::GetG2Packet(G2Packet& g2packet, address4& address)
{
	//if there is complete G2 packet available, build it and return true
	std::map<PacketSequence, UdpPacket>::iterator i;
	for(i = cache.begin(); i != cache.end(); i++)
		if(i->second.IsCompleted()) 
			break;
	if(i == cache.end()) return false;
	
	try{
		i->second.BuildG2Packet(g2packet);
	} catch (bad_packet) {
		cache.erase(i);
		return false;
	}
	address = i->second.Address();
	cache.erase(i);
	return true;
}

void UdpPacket::BuildG2Packet(G2Packet& packet)
{
	//unite all parts and build G2 packet from it
	assert(parts_counter == parts.size());
	Buffer buffer;
	for(uint i = 0; i < parts.size(); i++)
		buffer.Put(parts[i].p_data, parts[i].size);
	//TODO compressed
	if(compressed && !buffer.Uncompress()) {
		verb.fix << "Can't uncompress packet" << verb.flush;
		throw bad_packet();
	}
	
	packet.Set(buffer);
	//ReadPacket(buffer.Get(), buffer.Size(), &packet);
}


address4 UdpPacket::Address() const
{
	return sender_address;
}

int DepartureCache::Size()
{
	MLock lock(mx);
	return cache.size();
}

void UdpTransceiver::SenderLoop()
{
	verb.adv << "Thread " << pthread_self() << ": Transceiver sender" << verb.flush;
	verb.bas << "UDP Sender started" << verb.flush;
	
	byte buf[MTU];
	address4 addr;
	Period period_verb;
	period_verb.SetSeconds(5);
	while(true){
		if(period_verb.Set()) verb.dev << "Transceiver::sender. Packets pending: " << ToString(departure_cache.Size()) << verb.flush;
		int timeout = GetMaxOut() / MTU;
		usleep(timeout);
		int buf_size = departure_cache.Get(buf, addr);
		if(buf_size > 0){
			sockaddr_in sa;
			sa.sin_family=AF_INET;
			sa.sin_port=htons(addr.port);
			sa.sin_addr.s_addr=addr.ip;
			int fromlen = sizeof(sa);
			int n = sendto(skt, buf, buf_size, 0, (sockaddr*)&sa, fromlen);
			
			if (n > 0) TakeOut(n);

			if(n < 1) {
				std::cout << "Problem in udp sender" << std::endl;
			}
		}
		else 
			usleep(250*1000);
	}
	
}

void EncodeHeader(const PacketHeader& header, byte* p_head )
{
	memset(p_head, 0, 8);
	
	strncpy((char*)p_head, "GND", 3);
//p_head += 3;
	
	if(header.compressed) p_head[3] |= 0x01;
	if(header.acknowledge) p_head[3] |= 0x02;
//	p_head++;
	
	memcpy(p_head+4, &header.sequence, 2);
	
	p_head[6] = header.part_number;
	p_head[7] = header.total_parts;
	

}

int DepartureCache::Get(byte* buf, address4& addr)
{
	const int delay = 10;
	std::vector<DeparturePacket>::iterator i;
	int sz = 0;
	MLock lock(mx);

	for(i = cache.begin(); i != cache.end(); i++) {
		if(i->sent_time + delay <= uint(time(0))) {
			addr = i->address;
			i->sent_time = time(0);
			sz = 8 + i->data_size;	
			
			byte head[8];
			EncodeHeader(i->header, head);
			memcpy(buf, head, 8);
			if(i->p_data)
				memcpy(buf + 8, i->p_data, i->data_size);
			else 
				assert (i->data_size == 0);
			
			if( ! i->header.acknowledge ) {
				if(i->p_data) delete[] i->p_data;
				i = cache.erase(i);
			}
			//std::cout << sz << std::endl;
			return sz;
		}
	}
	return sz;
}
	
void DepartureCache::Acknowledge(const PacketHeader& header) {
	std::vector<DeparturePacket>::iterator i;
	MLock lock(mx);
	for(i = cache.begin(); i != cache.end(); i++) {
		if(i->header.sequence == header.sequence && 
		   i->header.part_number == header.part_number &&
		   i->header.total_parts == header.total_parts)
		{
			if(i->p_data) delete[] i->p_data;
			cache.erase(i);
			return;
		}
	}
}
void DepartureCache::Add(const PacketHeader& header, const byte* buf, int len, const address4& addr)
{
	DeparturePacket pk;
	pk.address = addr;
	pk.header = header;
	if(len && buf){
		pk.p_data = new byte[len];
		memcpy(pk.p_data, buf, len);
		pk.data_size = len;
	}
	
	MLock lock(mx);
	cache.push_back(pk);
}

void DepartureCache::Add(const G2Packet& packet, const address4& addr)
{
	MLock lock(mx);
	const int MTU = 512;
	const int PAYLOAD_SIZE = MTU - 8;
	
	byte* p_pack;
	int pack_size = packet.Pack(&p_pack);
		
	
	PacketHeader header;
	header.part_number = 1;
	header.sequence = rand() % 65536; //TODO must be unique
	if(pack_size % PAYLOAD_SIZE) 
		header.total_parts = pack_size / PAYLOAD_SIZE + 1;
	else
		header.total_parts = pack_size / PAYLOAD_SIZE;
	

	for(int i = 0; i < pack_size; i += PAYLOAD_SIZE, header.part_number++) {
		DeparturePacket pk;
		
		pk.address = addr;
		pk.header = header;
		
		int len = (i + PAYLOAD_SIZE <= pack_size) ? PAYLOAD_SIZE : pack_size - i;
		assert(len > 0);
		pk.p_data = new byte[len];
		memcpy(pk.p_data, p_pack + i, len);
		pk.data_size = len;
		
		cache.push_back(pk);
	}
		
	delete[] p_pack;
	//for(int i = 0; i < cache.size(); i++)
		//std::cout << std::string((char*)cache[i].p_data, cache[i].data_size) << std::endl;
}


void RequestSenderUdp::Send(const G2Packet& pk)
{
	p_transceiver->Send(pk, address);
}

address4 RequestSenderUdp::Address()
{
	return address;
}

RequestSenderUdp::RequestSenderUdp(const address4& addr, UdpTransceiver* p)
{
	p_transceiver = p;
	address = addr;
}


UdpTransceiver::UdpTransceiver(NetManager* p)
{
	p_net = p;
}

void UdpTransceiver::Send(const G2Packet& pk, const address4& addr)
{
//	std::cout << PacketName(pk.Type()) << std::endl;

	if( departure_cache.cache.size() > 5000 ) {
		verb.fix << "Departure cache overflow" << verb.flush;
	}
//	verb.Print(PacketName(pk.Type()) +" >> UDP (" +AddrToStr(addr) +")", verb.DEV);
	//verb.Print("UDP: sending " + pk.Name() + " to " + AddrToStr(addr));
	departure_cache.mx.Lock();
	//std::cout << "UDP: " << arrival_cache.cache.size() << "   " << departure_cache.cache.size() << std::endl;
	departure_cache.mx.Unlock();
	departure_cache.Add(pk, addr);
}

