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

namespace g2
{
	class Packet;

namespace udp
{

const std::size_t UDP_MTU = 512;

typedef std::vector <char> Payload;
typedef std::vector <char> RawPacket;

class PacketError: public std::runtime_error
{
	explicit PacketError(const std::string& msg): std::runtime_error(msg) {}
};

struct Header
{
	Header(): deflate(false), acknowledge(false), sequence(0), partNumber(0), totalParts(0) {}
	void Pack(RawPacket& pk) const;
	void Unpack(const RawPacket& pk) const throw;


	bool deflate;
	bool acknowledge;
	int sequence;
	uint8 partNumber;
	uint8 totalParts;
};

class DepartureCache
{
public:
	void Acknowlege(uint packetId, uint partId);
	void Add(EndpointV4 endpoint, const g2::Packet& packet, bool acknowledge = false);

	template <typename T>
	std::size_t Get(T iBytes, EndpointV4& endpoint)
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

			if(i->header.acknowlege && i->attempts < MAX_ATTEMPTS)
				cache_.push_back(*i);

			cache_.erase(i);
		}

		return size;
	}
		
private:
	struct Packet
	{
		Packet(): timestamp(0), attempts(0) {}
		PacketHeader header;
		std::time_t timestamp;
		uint8 attempts;
		Payload payload;
		EndpointV4 endpoint;
	};

	typedef std::list<Packet> Cache;
	enum {DELAY = 5};
	enum {MAX_ATTEMPTS = 3};
	enum {MTU = 512};
	enum {HEADER_SIZE = 8};
	enum {PAYLOAD_SIZE = UDP_MTU - HEADER_SIZE};
	Cache cache_;
};

class ArrivalCache
{
public:
	template <typename T> 
	void Put(T iBegin, T iEnd, EndpointV4 endpoint)
	{
		PacketHeader header;

		try
		{
			iBegin = header.Unpack(iBegin);
		}
		catch (std::runtime_error&)
		{
			return;
		}

		Cache::iterator i = cache_.find(header.id);

		if(i == cache_.end())
			i = cache_.insert(Packet(ebdpoint, header)); 

		if(header.totalParts != i->parts.size())
			return;

		if(i->parts[header.partNumber].empty() && iBegin != iEnd)
		{
			i->parts[header.partNumber].assign(iBegin, iEnd);
			i->validParts++;
			if(i->validParts == i->parts.size())
			{
				OnCompleted(i->second);
				cache_.erase(i);
			}
		}
	}

private:
	void OnCompleted(const Packet& pk);
	struct Packet
	{
		Packet(EndpointV4 e, PacketHeader h): header(h), parts(h.totalParts), created(time(0)), validParts(0), endpoint(e) {}
		PacketHeader header;
		std::vector<Payload> parts;
		std::time_t created;
		int validParts;
		bool deflate_;
		EndpointV4 endpoint;
	};

	typedef std::map<PacketID, Packet> Cache;
	typedef std::pair<EndpointV4, G2Packet> AddressedPacket;

	Cache cache_;
	std::queue <AddressedPacket> completed_;
};

} //udp

} //g2

#endif //TRINTERNALS_HPP
