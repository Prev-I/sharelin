/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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
#include "structures.hpp"
#include <limits>

template <typename T> 
void InsertHash(G2::Packet& q2, const T& hash, const std::string& prefix)
{
	G2::PacketIterator i = q2.packets.add(G2::PacketType::URN);
	i->payload.write(prefix.begin(), prefix.end());
	i->payload.write_pod(char(0));
	i->payload.write(hash.begin(), hash.end());
}

G2Searcher::G2Searcher(const SearchCriteria& criteria, uint rate, GUID guid, ID id):
	criteria_(criteria),
	rate_(rate),
	guid_(guid),
	id_(id),
	timestamp_(0)
{
}

void G2Searcher::SetRate(uint rate)
{
	rate_ = rate;
}

SearchCriteria G2Searcher::GetCriteria() const
{
	return criteria_;
}

SearchResult G2Searcher::GetResult(ID id) const
{
	std::size_t i = 0;
	for(i = 0; i < results_.size(); ++i)
		if(results_[i].id == id)
			break;

	if(i == results_.size()) throw std::runtime_error("Bad id");

	return results_[i];
}	

ID G2Searcher::GetID()
{
	return id_;
}

bool ValidateHit(const QueryHit& hit, const SearchCriteria& criteria)
{
	const file_offset_t min = criteria.min;
	const file_offset_t max = criteria.max;

	if(hit.sha1.Empty() && hit.ttr.Empty() && 
		hit.md5.Empty() && hit.ed2k.Empty()) 
		return false;
				
	if(min && hit.size < min) return false;
	if(max && hit.size > max) return false;
				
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

bool G2Searcher::Searched(ip::Address addr)
{
	HubsContainer::const_iterator i = searchedHubs_.find(addr);
	return i != searchedHubs_.end() && Time::Since(i->second) < 60 * 60;
}

bool G2Searcher::AddSearched(ip::Address addr)
{
	const bool success = !Searched(addr);

	if(success) searchedHubs_[addr] = Time::Now();

	return success;
}

void G2Searcher::BuildQuery(G2::Packet& q2)
{
	q2.type = G2::PacketType::Q2;
	q2.payload.write(guid_.Get(), guid_.Get() + GUID::Size());
	if(criteria_.min || criteria_.max)
	{
		G2::PacketIterator i = q2.packets.add(G2::PacketType::SZR);
		i->payload.write_pod(criteria_.min);
		i->payload.write_pod(criteria_.max == 0 ? std::numeric_limits<uint64>::max() : criteria_.max);
	}

	if(!criteria_.dn.empty())
		q2.packets.add(G2::Packet(G2::PacketType::DN, G2::Payload(criteria_.dn.begin(), criteria_.dn.end())));

	if(!criteria_.sha1.Empty() && !criteria_.ttr.Empty())
		InsertHash(q2, Hashes::BP(criteria_.sha1, criteria_.ttr), "bp");
	else
	{
		if(!criteria_.sha1.Empty())
   			InsertHash(q2, criteria_.sha1, "sha1");
		if(!criteria_.ttr.Empty())
   			InsertHash(q2, criteria_.ttr, "ttr");
	}

	if(!criteria_.md5.Empty())
		InsertHash(q2, criteria_.md5, "md5");

	if(!criteria_.ed2k.Empty())
		InsertHash(q2, criteria_.ed2k, "ed2k");
}

void G2Searcher::BuildQuery(G2::Packet& q2, ip::Endpoint endpoint, uint32 qkey)
{
	BuildQuery(q2);
	G2::PacketIterator i = q2.packets.add(G2::PacketType::UDP);
	i->payload.write_pod(endpoint.address.value);
	i->payload.write_pod(endpoint.port);
	i->payload.write_pod(qkey);
}

void G2Searcher::OnHit(const G2::Packet& qh2, ip::Endpoint fromEndpoint)
{
	if(rate_ == 0) return;
	if(results_.size() > 2000) return;

	std::vector <QueryHit> hits;
	std::vector <ip::Endpoint> hubs;
	ip::Endpoint senderEndpoint = fromEndpoint;
	GUID senderGuid;
	for(G2::PacketsContainer::const_iterator i = qh2.packets.begin(); i != qh2.packets.end(); ++i)
	{
		switch (i->type)
		{
			case G2::PacketType::GU: 
				i->payload.read(senderGuid.Bytes(), 16); 
				if(searchedGuids_.find(senderGuid) != searchedGuids_.end())
					return;
				break;

			case G2::PacketType::NA:
				senderEndpoint = 
					ip::Endpoint(i->payload.read_pod<uint32>(), 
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
				hubs.push_back(ip::Endpoint(i->payload.read_pod<uint32>(), 
							i->payload.read_pod<uint16>(4))); 
				break;
		}

	}

	//searchedNodes_.insert(senderEndpoint);
	searchedGuids_.insert(senderGuid);

	for(std::size_t i = 0; i < hits.size(); i++) 
	{
		SearchResult sr;
		sr.id = results_.size();
		sr.host.guid = senderGuid;
		sr.host.endpoint = senderEndpoint;
		sr.host.hubs = hubs;
		sr.hit = hits[i];
		results_.push_back(sr);
	}
}

