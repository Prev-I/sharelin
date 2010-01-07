/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov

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

#include "trinternals.hpp"
#include "buffer.hpp"

using g2::udp;
void udp::Header::Pack(udp::RawPacket& pk)
{
	pk.push_back('G');
	pk.push_back('N');
	pk.push_back('D');

	char flags = 0;
	if(deflate) flags |= 0x01;
	if(acknowledge) flags |= 0x02;
	pk.push_back(flags);

	pk.push_back(sequence & 0xFF);
	pk.push_back((sequence >> 8) & 0xFF);
	pk.push_back(partNumber);
	pk.push_back(totalParts);
}

void udp::Header::Unpack(const udp::RawPacket& pk)
{
	udp::RawPacket::const_iterator i = pk.begin();

	if(*i++ != 'G') throw udp::packet_error("GND failed");
	if(*i++ != 'N') throw udp::packet_error("GND failed");
	if(*i++ != 'D') throw udp::packet_error("GND failed");

	deflate = *i & 0x1;
	acknowledge = *i & 0x2;
	++i;

	sequence = *i++;
	sequence += *i++ << 8;

	partNumber = *i++;

	totalParts = *i;
}

void udp::DispatchCache::Acknowlege(uint16 packetId, uint8 partId)
{
	for(Cache::iterator i = cache_.begin(); i != cache_.end(); ++i)
	{
		if(i->header.packetId == packetId && i->header.partId == partId)
		{
			cache_.erase(i);
			return;
		}
	}
}

void udp::DispatchCache::Add(const G2Packet& packet, EndpointV4, bool acknowlege)
{
	Buffer buf;
	packet.Pack(buf);

	Header hd;
	hd.deflate = false;
	if(buf.size() > MIN_DEFLATE)
	{
		try
		{
			buf.Compress();
		}
		catch(zlib::error& err)
		{
			verb.fix << "UDP packet compress error: " << err.what() << verb.flush;
			return;
		}
		hd.deflate = true;
	}
	hd.acknowlege = acknowlege;
	hd.packetId = rand() & 0xFFFF;
	hd.totalParts = buf.size() / PAYLOAD_SIZE + (buf.size() % PAYLOAD_SIZE ? 1 : 0);
	
	for(uint i = 0; i < buf.size(); i += PAYLOAD_SIZE)
	{
		OutPacket pk;
		pk.header = hd;
		pk.endpoint = endpoint;
		pk.payload.assign(buf.begin() + i, 
				buf.begin() + (buf.size() - i > PAYLOAD_SIZE ? PAYLOAD_SIZE : buf.size() - i));

		cache_.push_back(pk);

		hd.partId++;
	}
}

void udp::ArrivalCache::OnCompleted(const ArrivalCache::Packet& pk)
{
	Buffer buf;

	for(PartsContainer::iterator i = pk.parts.begin(); i != pk.parts.end(); ++i)
		buf.insert(raw.end(), i->begin(), i->end());

	if(pk.header.deflate)
	{
		try
		{
			buf.Uncompress())
		}
		catch(zlib::error& e)
		{
			verb.adv << "UDP packet uncompress error: " << e.what() << verb.flush;
			return;
		}
	}

	G2Packet g2pk;
	try
	{
		g2pk.Set(buf);	
	}
	catch(G2Packet::Error&)
	{
		verb.dev << "UDP can't build incomming packet." << verb.flush;
		return;
	}

	completed_.push(g2pk);
}


