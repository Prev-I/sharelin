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

bool G2Searcher::Searched(Net::IpAddress ip)
{
	HubsType::const_iterator i = searchedHubs.find(ip);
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

