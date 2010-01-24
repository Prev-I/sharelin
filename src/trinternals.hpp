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

#ifndef TRINTERNALS_HPP
#define TRINTERNALS_HPP

#include <list>
#include <vector>
#include <stdexcept>
#include <queue>
#include "g2packet.hpp"
#include <string>
#include "net.hpp"
#include <iostream>
#include "debug.hpp"

namespace Udp
{

const std::size_t MTU = 512;
const std::size_t HEADER_SIZE = 8;

typedef std::vector <char> Payload;
typedef std::vector <char> RawPacket;
typedef uint16 PacketID;

class PacketError: public std::runtime_error
{
public:
	PacketError(const std::string& msg): std::runtime_error(msg) {}
};

struct Header
{
	Header(): deflate(false), acknowledge(false), id(0), partNumber(0), totalParts(0) {}

	template <typename T> T Pack(T i)
	{
		*i++ = 'G';
		*i++ = 'N';
		*i++ = 'D';

		*i = 0;
		if(deflate) *i |= 0x01;
		if(acknowledge) *i |= 0x02;
		i++;

		*i++ = (id >> 8) & 0xFF;
		*i++ = id & 0xFF;

		*i++ = partNumber;
		*i++ = totalParts;

		return i;
	}

	template <typename T> T Unpack(T i)
	{
		if(*i++ != 'G') throw PacketError("GND failed");
		if(*i++ != 'N') throw PacketError("GND failed");
		if(*i++ != 'D') throw PacketError("GND failed");

		deflate = *i & 0x1;
		acknowledge = *i & 0x2;
		++i;

		id = *i++ << 8;
		id += *i++;

		partNumber = *i++;
		totalParts = *i++;

		return i;
	}

	bool deflate;
	bool acknowledge;
	PacketID id; //sequence
	uint8 partNumber;
	uint8 totalParts;
};

class DepartureCache
{
public:
	void Acknowlege(PacketID id, uint8 number);
	void Put(const G2::Packet& packet, Net::Endpoint ep, bool acknowledge = false);
	void Put(Header header, Net::Endpoint ep);

	template <typename T>
	std::size_t Get(T iBytes, Net::Endpoint& endpoint)
	{
		std::size_t size = 0;

		if(!cache_.empty() && cache_.begin()->timestamp + DELAY < time(0))
		{
			const Cache::iterator i = cache_.begin();

			size = HEADER_SIZE + i->payload.size();
			iBytes = i->header.Pack(iBytes);
			++iBytes;
			std::copy(i->payload.begin(), i->payload.end(), iBytes);
			endpoint = i->endpoint;

			i->attempts++;
			i->timestamp = time(0);

			if(i->header.acknowledge && i->attempts < MAX_ATTEMPTS)
				cache_.push_back(*i);

			cache_.erase(i);
		}

		return size;
	}
		
private:
	struct Packet
	{
		Packet(): timestamp(0), attempts(0) {}
		Packet(Header h, Net::Endpoint e): header(h), timestamp(0), attempts(0), endpoint(e) {}
		Header header;
		std::time_t timestamp;
		uint8 attempts;
		Payload payload;
		Net::Endpoint endpoint;
	};

	typedef std::list<Packet> Cache;
	enum {DELAY = 5};
	enum {MAX_ATTEMPTS = 3};
	enum {MTU = 512};
	enum {PAYLOAD_SIZE = MTU - HEADER_SIZE};
	enum {MIN_DEFLATE = PAYLOAD_SIZE + 1};
	Cache cache_;
};

class ArrivalCache
{
public:
	template <typename T> 
	void Put(T iBegin, T iEnd, Net::Endpoint endpoint)
	{
		//std::cout << "ARRIVAL" << std::endl;
		//Debug::PrintHex(iBegin, iEnd);
		Header header;

		try
		{
			iBegin = header.Unpack(iBegin);
		}
		catch (std::runtime_error&)
		{
			std::cout << "ARRIVAL: CANT UNPACK HEADER" << std::endl;
			return;
		}

		if(header.partNumber == 0)
		{
			std::cout << "FIXME: partNumber = 0" << std::endl;
			return;
		}

		//Debug::PrintHex(iBegin, iEnd);
		Cache::iterator i = cache_.find(header.id);

		if(i == cache_.end())
			i = cache_.insert(std::make_pair(header.id, Packet(endpoint, header))).first; 

		if(header.totalParts != i->second.parts.size())
		{
			std::cout << "ARRIVAL: PARTS MISMATCH" << std::endl;
			return;
		}

		if(i->second.parts.at(header.partNumber - 1).empty() && iBegin != iEnd)
		{
		//	std::cout << "ARRIVAL: ADDING PART" << std::endl;
			i->second.parts.at(header.partNumber - 1).assign(iBegin, iEnd);
			i->second.validParts++;
		//	std::cout << i->second.validParts << " " << i->second.parts.size() << std::endl;
		//	std::cout << int(header.partNumber - 1) << std::endl;
			if(i->second.validParts == i->second.parts.size())
			{
				OnCompleted(i->second);
				cache_.erase(i);
			}
		}
		else if(!i->second.parts[header.partNumber - 1].empty())
		{
			std::cout << "CHUNK is avaliable" << std::endl;
		}

	}

	bool Get(G2::Packet& pk, Net::Endpoint& endpoint);

private:
	typedef std::vector <Payload> PartsContainer;
	struct Packet
	{
		Packet(Net::Endpoint e, Header h): header(h), parts(h.totalParts), created(time(0)), validParts(0), endpoint(e) {}
		Header header;
		PartsContainer parts;
		std::time_t created;
		uint validParts;
		bool deflate_;
		Net::Endpoint endpoint;
	};

	void OnCompleted(const Packet& pk);

	typedef std::map<PacketID, Packet> Cache;
	typedef std::pair<G2::Packet, Net::Endpoint> AddressedPacket;

	Cache cache_;
	std::queue <AddressedPacket> completed_;
};

} //udp

#endif //TRINTERNALS_HPP
