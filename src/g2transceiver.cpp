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

#include "g2transceiver.hpp"
#include "g2packet.hpp"
#include "misc.hpp"
#include <iostream>
#include "g2net.hpp"
#include "verbose.hpp"

extern Verbose verb;

const std::size_t HEADER_SIZE = 8;

bool DecodeHeader(const byte* buf, PacketHeader& header)
{
	if(buf[0] != 'G' || buf[1] != 'N' || buf[2] != 'D')
		return false;
	
	if(buf[3] & 0x1) header.compressed = true;
	if(buf[3] & 0x2) header.acknowledge = true;
	
	header.sequence = buf[4] + (buf[5] << 8);
	assert(*(&header.sequence[0]) == buf[4] && *(&header.sequence[1]) == buf[5]);
	header.part_number = buf[6];
	header.total_parts = buf[7];

	return true;

}

G2Transceiver::G2Transceiver(ba::io_service& io, uint16 port):
	io_(io),
	socket_(io, ba::ip::udp::endpoint(ba::ip::udp::v4(), port)),
	timer_(io, boost::posix_time::seconds(1))
{
	socket_.async_receive_from(ba::buffer(buffer_, MAX_BUFFER_SIZE), sender_, 
			boost::bind(&G2Transceiver::OnReceived, this, ba::placeholders::error, ba::placeholders::bytes_transferred));
	
}

void G2Transceiver::OnReceived(const bs::error_code& err, std::size_t bytesReceived)
{
	PacketHeader header;
	EndpointV4 endpoint(sender_.address(), sender_.port());

	if(!err && bytesReceived >= HEADER_SIZE && DecodeHeader(buffer_, header))
	{
		if(bytesReceived == HEADER_SIZE || header.totalParts == 0)
		{
			//ack received
		}
		else 
		{
			if(header.acknowledge)
			{
				PacketHeader ackHeader = header;
				ackHeader.compressed = false;
				ackHeader.acknowledge =false;
				ackHeader.totalParts = 0;
				Dispatch(UdpPacket(endpoint, ackHeader));
			}

			OnPacketPart(bytesReceived, endpoint);

		}
	}
	else
		verb.fix << "G2Transceiver::OnReceived error" << verb.flush;

	socket_.async_receive_from(ba::buffer(buffer_, MAX_BUFFER_SIZE), sender_, 
			boost::bind(&G2Transceiver::OnReceived, this, ba::placeholders::error, ba::placeholders::bytes_transferred));
}

void G2Transceiver::OnPacketPart(std::size_t bytesReceived, EndpointV4 endpoint)
{
	PacketHeader header;
	DecodeHeader(buffer_, header);

	PacketsCache::iterator i = packetsIn_.find(header.packetId);
	if(i == packetsIn_.end())
	{
		packetsIn_.insert(std::make_pair(header.packetId, UdpPacket(header)));
	}
	else
	{
		UdpPacket& packet = i->second;
		packet.Add(header.part, buffer_ + HEADER_SIZE, bytesReceived - HEADER_SIZE);
		if(packet.Complete())
		{
			G2Packet pk;
			try
			{
				packet.Compose(pk);
				switch(pk.Type())
				{
					case PI: case PO: case Q2:
						g2net_.OnPacket(pk, endpoint);
						break;
				}
			}
			catch(std::runtime_error& err)
			{
				verb.dev << "Packet error in transceiver: " << err.what() << verb.flush;
			}
			packetsIn_.erase(i);
		}
	}
}

void G2Transceiver::Send(EndpointV4 endpoint, const G2Packet& packet)
{
	
}

void 
void UdpPacket::Add(uint part, const char* buf, std::size_t length)
{
	PacketHeader header;
	const uint8 n = part - 1;
	//TODO check if we already have this packet
	if(n < parts_.size() && !parts_[n].acknowledge)
	{
		parts[n].Assign(buf, buf + length);
		++validParts_;
	}
}

bool UdpPacket::Complete()
{
	return validParts_ == parts_.size();
}

UdpPacket::UdpPacket(EndpointV4 endpoint, uint16 id, uint total, bool deflate):
	endpoint_(endpoint), id_(id), parts_(total), deflate_(deflate)
{
	created_ = std::time(0);
	validParts_ = 0;
}

UdpPacket::UdpPacket(EndpointV4 endpoint, PacketHeader header):
	endpoint_(endpoint), id_(header.id), parts_(header.parts), deflate_(header.deflate)
{
	created_ = std::time(0);
	validParts_ = 0;
}

void UdpPacket::Compose(G2Packet& pk)
{
	std::vector<char> rawPacket;

	for(PartsContainer::iterator i = parts_.begin(); i != parts_.end(); ++i)
		rawPacket.insert(rawPacket.end(), i->begin(), i->end());

	Uncompress(rawPacket.begin(), rawPacket.end());

	pk.Set(rawPacket.begin(), rawPacket.end());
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

