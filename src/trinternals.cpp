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
#include "g2packet.hpp"
#include <assert.h>
#include <iostream>
#include "debug.hpp"

void Udp::DepartureCache::Acknowlege(PacketID id, uint8 number)
{
	for(Cache::iterator i = cache_.begin(); i != cache_.end(); ++i)
	{
		if(i->header.id == id && i->header.partNumber == number)
		{
			cache_.erase(i);
			return;
		}
	}
}

void Udp::DepartureCache::Put(Udp::Header header, Net::Endpoint endpoint)
{
	cache_.push_back(Packet(header, endpoint));
}

void Udp::DepartureCache::Put(const G2::Packet& packet, Net::Endpoint endpoint, bool acknowledge)
{
	Buffer buf;
	packet.Pack(buf);
	//std::cout << "Departure: " << StaticName::ToString(packet.type) << std::endl;

	Header hd;
	hd.deflate = false;
	if(buf.size() > MIN_DEFLATE)
	{
		try
		{
			buf.compress();
		}
		catch(ZLib::Error& err)
		{
			std::cerr << "UDP packet compress error: " << err.what() << std::endl;
			return;
		}
		hd.deflate = true;
	}
	hd.acknowledge = acknowledge;
	hd.id = rand() & 0xFFFF;
	hd.totalParts = buf.size() / PAYLOAD_SIZE + (buf.size() % PAYLOAD_SIZE ? 1 : 0);
	hd.partNumber = 0;
	
	for(uint i = 0; i < buf.size(); i += PAYLOAD_SIZE)
	{
		Packet pk;
		pk.header = hd;
		pk.header.partNumber++;
		pk.endpoint = endpoint;
		pk.payload.assign(buf.begin() + i, 
				buf.begin() + (buf.size() - i > PAYLOAD_SIZE ? PAYLOAD_SIZE : buf.size() - i));

		cache_.push_back(pk);
	}
}

bool Udp::ArrivalCache::Get(G2::Packet& pk, Net::Endpoint& endpoint)
{
	bool empty = completed_.empty();

	if(!empty)
	{
		pk = completed_.front().first;
		endpoint = completed_.front().second;
		completed_.pop();
	}

	return !empty;
}
	
void Udp::ArrivalCache::OnCompleted(const ArrivalCache::Packet& pk)
{
	Buffer buf;
	//std::cout << "ONCOMPLETED" << std::endl;
	//Debug::PrintHex(pk.parts.begin()->begin(), pk.parts.begin()->end());

	for(PartsContainer::const_iterator i = pk.parts.begin(); i != pk.parts.end(); ++i)
		buf.insert(buf.end(), i->begin(), i->end());

	//Debug::PrintHex(buf.begin(), buf.end());
	if(pk.header.deflate)
	{
		try
		{
			buf.uncompress();
		}
		catch(ZLib::Error& e)
		{
	//		std::cerr << "UDP packet uncompress error: " << e.what() << std::endl;
			return;
		}
	}

	G2::Packet g2pk;
	try
	{
		g2pk.Assign(buf);	
	}
	catch(G2::Packet::Error&)
	{
	//	std::cerr << "UDP can't build incomming packet." << std::endl;
		return;
	}

	completed_.push(std::make_pair(g2pk, pk.endpoint));
}


