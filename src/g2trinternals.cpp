#include "g2trinternals.hpp"

using namespace g2::udp;

void DispatchCache::Acknowlege(uint16 packetId, uint8 partId)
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

void DispatchCache::Add(EndpointV4 endpoint, const G2Packet& packet)
{
	std::vector<char> buf;
	packet.Pack(buf);

	Header hd;
	hd.deflate = false; //TODO
	hd.acknowlege = false; //TODO
	hd.packetId = GenPacketID();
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

void ArrivalCache::OnCompleted(const ArrivalCache::Packet& pk)
{
	std::vector <char> raw;

	for(PartsContainer::iterator i = pk.parts.begin(); i != pk.parts.end(); ++i)
		raw.insert(raw.end(), i->begin(), i->end());

	if(pk.header.deflate)
		ZLib::Uncompress(raw);

	G2Packet g2pk;
	try
	{
		g2pk.Set(raw);	
	}
	catch(...)
	{
		return;
	}

	completed_.push(g2pk);
}


