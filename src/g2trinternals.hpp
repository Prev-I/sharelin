
#ifndef G2TRINTERNALS_HPP
#define G2TRINTERNALS_HPP

#include <list>
#include <vector>

namespace g2
{
namespace udp
{

typedef std::vector <char> Payload;

struct PacketHeader
{
	PacketHeader(): deflate(false), acknowledge(false), sequence(0), partNumber(0), totalParts(0) {}

	template <typename T>
	void Pack(T i)
	{
		*i++ = 'G';
		*i++ = 'N';
		*i++ = 'D';

		*i = 0;
		if(deflate) *i |= 0x01;
		if(acknowlege) *i |= 0x02;
		++i;

		*i++ = sequence & 0xFF;
		*i++ = (sequence >> 8) & 0xFF;
		*i++ = partNumber;
		*i = totalParts;
	}

	template <typename T>
	void Unpack(T i) throw
	{
		if(*i++ != 'G') throw std::runtime_error();
		if(*i++ != 'N') throw std::runtime_error();
		if(*i++ != 'D') throw std::runtime_error();

		deflate = *i & 0x1;
		acknowlege = *i & 0x2;
		++i;

		sequence = *i++;
		sequence += *i++ << 8;

		partNumber = *i++;

		totalParts = *i;
	}

	bool deflate;
	bool acknowledge;
	int sequence;
	uint8 partNumber;
	uint8 totalParts;
};

class DispatchCache
{
public:
	void Acknowlege(uint packetId, uint partId);
	void Add(EndpointV4 endpoint, const UdpPacket& packet);

	template <typename T>
	bool Get(EndpointV4& endpoint, T iBytes)
	{
		//TODO optimize

		for(Cache::iterator i = cache_.begin(); i != cache_.end(); ++i)
		{
			if(i->timestamp + DELAY < time(0))
			{
				i->header.Pack(iBytes);
				std::copy(i->payload.begin(), i->payload.end(), iBytes);
				endpoint = i->endpoint;
				i->timestamp = time(0);
				i->attempts++;

				if(!i->header.acknowlege || i->attempts >= MAX_ATTEMPTS)
					cache_.erase(i);

				return true;
			}
		}

		return false;
	}
		
private:
	struct OutPacket
	{
		OutPacket(): timestamp(0), attempts(0) {}
		PacketHeader header;
		std::time_t timestamp;
		uint8 attempts;
		Payload payload;
	};

	typedef std::list<OutPacket> Cache;
	enum {DELAY = 5};
	enum {MAX_ATTEMPTS = 3};
	enum {MTU = 512};
	enum {PAYLOAD_SIZE = 512 - 8};
	Cache cache_;
};

class Packet 
{
public:
	Packet(EndpointV4 endpoint, uint16 id, uint total, bool deflate);
	Packet(EndpointV4 endpoint, PacketHeader header);
	bool Complete() const;
	void Compose(G2Packet& packet);
	void Add(uint part, const char* buf, std::size_t length);
	std::time_t Created();

private:
	std::vector <Payload> parts_;
	uint8 validParts_;
	bool deflate_;
	std::time_t created_;
	uint16 id_;
	EndpointV4 endpoint_;
};

} //udp

} //g2

#endif //G2TRINTERNALS_HPP
