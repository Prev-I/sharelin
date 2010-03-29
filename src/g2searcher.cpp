/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#include "g2searcher.hpp"
#include "g2packet.hpp"
#include "g2commons.hpp"

void TranslateHit(const G2::Packet& h, QueryHit& hit)
{
	assert(h.type == G2::PacketType::H);

	for(G2::PacketsContainer::const_iterator i = h.packets.begin(); i != h.packets.end(); ++i)
	{
		switch (i->type) 
		{
		case G2::PacketType::URN:
//			ExtractUrn(*i, hit.sha1, hit.ttr, hit.md5, hit.ed2k);
			break;
		case G2::PacketType::DN: 
		{
			int offset = 0;
			if(!i->packets.contains(G2::PacketType::SZ)) 
			{
				hit.size = i->payload.read_pod<uint32>();
				offset = 4;
			}

			i->payload.read(std::back_inserter(hit.dn), i->payload.size() - offset, offset);
			break;
		}

		case G2::PacketType::SZ: 
			hit.size = i->payload.size() == 8 ? 
				i->payload.read_pod<int64>() : i->payload.read_pod<int32>();
			break;
			//TODO other children
		}
	}
}

bool G2Searcher::Searched(Net::IpAddress ip)
{
	HubsContainer::const_iterator i = searchedHubs.find(ip);
	return i != searchedHubs.end() && Time::Since(i->second) < 60 * 60;
}

void G2Searcher::AddSearched(Net::IpAddress ip)
{
	assert(!Searched(ip));
	searchedHubs[ip] = Time::Now();
}

void G2Searcher::BuildQuery(G2::Packet& q2)
{
	q2.type = G2::PacketType::Q2;
	q2.payload.write(guid.bytes, guid.bytes + GUID::size);
	if(criteria.min || criteria.max)
	{
		G2::PacketIterator i = q2.packets.add(G2::PacketType::SZR);
		i->payload.write_pod(criteria.min);
		i->payload.write_pod(criteria.max);
	}

	if(!criteria.dn.empty())
		q2.packets.add(G2::Packet(G2::PacketType::DN, G2::Payload(criteria.dn.begin(), criteria.dn.end())));

}

void G2Searcher::BuildQuery(G2::Packet& q2, Net::Endpoint endpoint, uint32 qkey)
{
	BuildQuery(q2);
	G2::PacketIterator i = q2.packets.add(G2::PacketType::UDP);
	i->payload.write_pod(endpoint.ip.value);
	i->payload.write_pod(endpoint.port);
	i->payload.write_pod(qkey);
}

void G2Searcher::OnHit(const G2::Packet& qh2)
{
	if(rate == 0) return;
	std::vector <QueryHit> hits;
	std::vector <Net::Endpoint> hubs;
	Net::Endpoint senderEndpoint;
	GUID senderGuid;
	for(G2::PacketsContainer::const_iterator i = qh2.packets.begin(); i != qh2.packets.end(); ++i)
	{
		switch (i->type)
		{
			case G2::PacketType::GU: 
				i->payload.read(senderGuid.bytes, 16); 
				break;

			case G2::PacketType::NA:
				senderEndpoint = 
					Net::Endpoint(i->payload.read_pod<uint32>(), 
						i->payload.read_pod<uint16>(4));
				break;

			case G2::PacketType::V: break; //TODO it

			case G2::PacketType::H: 
				QueryHit hit;
				TranslateHit(*i, hit);
		}
	}

				//for(G2::PacketsContainer::const_iterator i = 

				/*
		
				int64 min = is->second->criteria_.min;
				int64 max = is->second->criteria_.max;
				if(hit.sha1.Empty() && hit.ttr.Empty() && hit.md5.Empty() && hit.ed2k.Empty() && hit.bp.Empty()) 
					continue;
				
				if((min || max) && (hit.size < min || hit.size > max)) 
					continue;
				
				hit.bp = ComposeBP(hit.sha1, hit.ttr);
		
				hits.push_back(hit);				
				*/

	/*	switch (i->type) {
			break;
			case G2_PACKET_NH: 
				hubs.push_back(address4(i->Read32(), i->Read16(4))); 
				break;
			
			//TODO other children
		}
	}
	
	//TODO improve approach
	for(uint i = 0; i < hits.size(); i++) 
	{
		if(pSearch->resultCache_.find(Search::ResultKey(sender_address, hits[i].dn)) != pSearch->resultCache_.end())
			continue;	

		if(ValidateResult(is->second->criteria_, hits[i]) || is->second->type_ == Search::DOWNLOAD)
		{
			srch::Result sr;
			sr.id = is->second->results_.size();
			sr.sender_guid = sender_guid;
			sr.sender_address = sender_address;
			sr.hubs = hubs;
			sr.hit = hits[i];
			pSearch->results_.push_back(sr);
			pSearch->resultCache_.insert(Search::ResultKey(sender_address, hits[i].dn));
		}
	}

*/

}

