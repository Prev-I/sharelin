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
#include "foreach.hpp"
#include "time.hpp"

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

void Udp::DepartureCache::Put(Udp::Header header, ip::Endpoint endpoint)
{
	cache_.push_back(Packet(header, endpoint));
}

void Udp::DepartureCache::Put(const g2::Packet& packet, ip::Endpoint endpoint, bool acknowledge)
{
	Buffer buf;
	buf.assign(packet.Bytes(), packet.Bytes() + packet.Size());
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

bool Udp::ArrivalCache::Put(const char* buffer, uint length, ip::Endpoint endpoint, g2::Packet& pk)
{
	Header header;
	if(!header.Unpack(buffer, length)) 
		return false;

	buffer += 8;
	length -= 8;

	if(header.partNumber == 0)
	{
		std::cout << "FIXME: partNumber = 0" << std::endl;
		return false;
	}

	Cache::iterator itPacket = cache_.find(header.id);

	if(itPacket == cache_.end())
	{
		itPacket = cache_.insert(std::make_pair(header.id, Packet(endpoint, header))).first; 
		for(uint i = 0; i < itPacket->second.parts.size(); ++i)
		{
			itPacket->second.parts[i] = pool_.Get();
			assert( itPacket->second.parts[i]);
		}
	}

	Packet& packet = itPacket->second;
	if(header.totalParts != packet.parts.size())
	{
		return false;
	}

	if(packet.parts.at(header.partNumber - 1)->empty() && length > 0)
	{
		packet.parts.at(header.partNumber - 1)->assign(buffer, length);
		packet.validParts++;

		if(packet.validParts == packet.parts.size())
		{
			bool good = OnCompleted(packet, pk);
			ErasePacket(itPacket);
			return good;
		}
	}
	/*
	else if(!i->second.parts[header.partNumber - 1].empty())
	{
		//std::cout << "CHUNK is avaliable" << std::endl;
	}
	*/
	return false;
}

/*
bool Udp::ArrivalCache::Get(g2::Packet& pk, ip::Endpoint& endpoint)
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
*/
	
bool Udp::ArrivalCache::OnCompleted(const ArrivalCache::Packet& pk, g2::Packet& g2pk)
{
	std::size_t size = 0;
	foreach(ByteVector* p, pk.parts) size += p->size();

	zbuf_.clear();
	foreach(ByteVector* p, pk.parts) zbuf_.append(p->data(), p->size());

	if(pk.header.deflate)
	{
		try
		{
			g2::Packet::Buffer* p = g2pk.GetBuffer();
			p->resize(size * 10);
			uint actualSize = ZLib::Uncompress(zbuf_.data(), zbuf_.size(), p->data(), p->size());
			p->resize(actualSize);
		}
		catch(ZLib::Error& e)
		{
//			std::cerr << "UDP packet uncompress error: " << e.what() << std::endl;
			return false;
		}
	}
	else g2pk.GetBuffer()->assign(zbuf_.data(), zbuf_.size());

	return true;
/*
	G2::Packet g2pk;
	try
	{
		g2pk.Assign(buf);	
		std::cout << "TESTING" << std::endl;
		g2::Packet pk1;
		pk1.Assign(&buf[0], buf.size());
		g2::Print(pk1);
		std::cout << "TESTING END" << std::endl;
	}
	catch(G2::Packet::Error&)
	{
	//	std::cerr << "UDP can't build incomming packet." << std::endl;
		return;
	}

	completed_.push(std::make_pair(g2pk, pk.endpoint));
	*/
}

void Udp::ArrivalCache::PurgeOld()
{
	std::time_t now = Time::Now();

	for(Cache::iterator i = cache_.begin(); i != cache_.end();)
	{
		if(now - i->second.created > 10)
		{
			Cache::iterator next = i;
			++next;
			ErasePacket(i);
			i = next;
		}
		else ++i;
	}
}

void Udp::ArrivalCache::ErasePacket(Udp::ArrivalCache::Cache::iterator itPacket)
{
	for(uint i = 0; i < itPacket->second.parts.size(); ++i)
		pool_.Release(itPacket->second.parts[i]);
	cache_.erase(itPacket);
}


