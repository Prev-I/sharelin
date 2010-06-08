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
#include "ip.hpp"
#include <iostream>
#include <map>
#include "bytepool.hpp"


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

	inline bool Unpack(const char* p, uint length)
	{
		if(length < 8) return false;
		if(p[0] != 'G' || p[1] != 'N' || p[2] != 'D') return false;

		p += 3;

		deflate = *p & 0x1;
		acknowledge = *p & 0x2;
		++p;

		id = *p++ << 8;
		id += *p++;

		partNumber = *p++;
		totalParts = *p;
		return true;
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
	void Put(const g2::Packet& packet, ip::Endpoint ep, bool acknowledge = false);
	void Put(Header header, ip::Endpoint ep);

	template <typename T>
	std::size_t Get(T iBytes, ip::Endpoint& endpoint)
	{
		std::size_t size = 0;

		if(!cache_.empty() && cache_.begin()->timestamp + DELAY < time(0))
		{
			const Cache::iterator i = cache_.begin();

			size = HEADER_SIZE + i->payload.size();
			iBytes = i->header.Pack(iBytes);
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
		Packet(Header h, ip::Endpoint e): header(h), timestamp(0), attempts(0), endpoint(e) {}
		Header header;
		std::time_t timestamp;
		uint8 attempts;
		Payload payload;
		ip::Endpoint endpoint;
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
	bool Put(const char* buf, uint length, ip::Endpoint, g2::Packet& pk);
	void PurgeOld();

//	bool Get(g2::Packet& pk, ip::Endpoint& endpoint);

private:
	typedef std::vector <ByteVector*> PartsContainer;
	struct Packet
	{
		Packet(ip::Endpoint e, Header h): header(h), parts(h.totalParts), created(time(0)), validParts(0), endpoint(e) {}
		Header header;
		PartsContainer parts;
		std::time_t created;
		uint validParts;
		bool deflate_;
		ip::Endpoint endpoint;
	};

	typedef std::map<PacketID, Packet> Cache;
	typedef std::pair<g2::Packet, ip::Endpoint> AddressedPacket;

	bool OnCompleted(const Packet& pk, g2::Packet& g2pk);
	void ErasePacket(Cache::iterator);


	Cache cache_;
	BytePool pool_;
	ByteVector zbuf_;
};

} //udp

#endif //TRINTERNALS_HPP
