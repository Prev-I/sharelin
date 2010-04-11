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

G2Searcher::G2Searcher(const SearchCriteria& criteria, uint8 rate, GUID guid, ID id):
	criteria_(criteria),
	rate_(rate),
	guid_(guid),
	id_(id)
{
}

void G2Searcher::SetRate(uint8 rate)
{
	rate_ = rate;
}

SearchCriteria G2Searcher::GetCriteria()
{
	return criteria_;
}

ID G2Searcher::GetID()
{
	return id_;
}

bool ValidateHit(const QueryHit& hit, const SearchCriteria& criteria)
{
	const int64 min = criteria.min;
	const int64 max = criteria.max;

	if(hit.sha1.Empty() && hit.ttr.Empty() && 
		hit.md5.Empty() && hit.ed2k.Empty()) 
		return false;
				
	if((min || max) && (hit.size < min || hit.size > max)) 
		return false;
				
	if( !(criteria.sha1.Empty() && criteria.ttr.Empty() && 
		criteria.md5.Empty() && criteria.ed2k.Empty()) )
	{
		const bool match = 
		!criteria.sha1.Empty() && criteria.sha1 == hit.sha1 ||
		!criteria.ttr.Empty() && criteria.ttr == hit.ttr ||
		!criteria.md5.Empty() && criteria.md5 == hit.md5 ||
		!criteria.ed2k.Empty() && criteria.ed2k == hit.ed2k;

		if(!match) return false;;
	}

	return true;
}

void TranslateHit(const G2::Packet& h, QueryHit& hit)
{
	assert(h.type == G2::PacketType::H);

	for(G2::PacketsContainer::const_iterator i = h.packets.begin(); i != h.packets.end(); ++i)
	{
		switch (i->type) 
		{
		case G2::PacketType::URN:
			ExtractUrn(*i, hit.sha1, hit.ttr, hit.md5, hit.ed2k);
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
	q2.payload.write(guid_.bytes, guid_.bytes + GUID::size);
	if(criteria_.min || criteria_.max)
	{
		G2::PacketIterator i = q2.packets.add(G2::PacketType::SZR);
		i->payload.write_pod(criteria_.min);
		i->payload.write_pod(criteria_.max);
	}

	if(!criteria_.dn.empty())
		q2.packets.add(G2::Packet(G2::PacketType::DN, G2::Payload(criteria_.dn.begin(), criteria_.dn.end())));

}

void G2Searcher::BuildQuery(G2::Packet& q2, Net::Endpoint endpoint, uint32 qkey)
{
	BuildQuery(q2);
	G2::PacketIterator i = q2.packets.add(G2::PacketType::UDP);
	i->payload.write_pod(endpoint.ip.value);
	i->payload.write_pod(endpoint.port);
	i->payload.write_pod(qkey);
}

void G2Searcher::AddQHub(HubWithKey hub)
{
	if(!Searched(hub.endpoint.ip))
		queryHubs.push_back(hub);
}

bool G2Searcher::GetQHub(HubWithKey& hub)
{
	while(!queryHubs.empty() && Searched(queryHubs.front().endpoint.ip))
		queryHubs.pop_front();

	if(!queryHubs.empty())
	{
		hub = queryHubs.front();
		queryHubs.pop_front();
	}

	return !queryHubs.empty();
}

void G2Searcher::OnHit(const G2::Packet& qh2, Net::Endpoint fromEndpoint)
{
	if(rate_ == 0) return;
	if(searchedNodes.find(fromEndpoint) != searchedNodes.end()) return;

	std::vector <QueryHit> hits;
	std::vector <Net::Endpoint> hubs;
	Net::Endpoint senderEndpoint = fromEndpoint;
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
			{
				QueryHit hit;
				TranslateHit(*i, hit);
				if(ValidateHit(hit, criteria_))
					hits.push_back(hit);				
				break;
			}

			case G2::PacketType::NH: 
				hubs.push_back(Net::Endpoint(i->payload.read_pod<uint32>(), 
							i->payload.read_pod<uint16>(4))); 
				break;
		}

	}

	if(searchedNodes.find(senderEndpoint) != searchedNodes.end())
		return;

	searchedNodes.insert(senderEndpoint);
	std::cout << searchedNodes.size() << std::endl;

	for(std::size_t i = 0; i < hits.size(); i++) 
	{
		SearchResult sr;
		sr.id = results.size();
		sr.senderGuid = senderGuid;
		sr.senderEndpoint = senderEndpoint;
		sr.hubs = hubs;
		sr.hit = hits[i];
		results.push_back(sr);
	}
}

