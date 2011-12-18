/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov <savthe@gmail.com>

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

#include "neighbors.hpp"
#include "../verb.hpp"
#include "../g2net.hpp"
#include "packethandler.hpp"
#include "manager.hpp"

namespace g2 {

Neighbors::Neighbors(Manager& manager): 
	manager_(manager) 
{
}

G2Node::Ptr Neighbors::get(ip::Address addr) const
{
	Nodes::const_iterator i = hubs_.find(addr);

	if(i == hubs_.end()) 
		throw std::runtime_error("Node not found");

	return i->second;
}

void Neighbors::onPacket(const g2::Packet& pk, const ip::Endpoint& e)
{
	manager_.packetHandler()->handle(pk, e, ip::protocol::TCP);
}

void Neighbors::attach(G2Node::Ptr p)
{
	hubs_[p->info().endpoint.address] = p;
}

void Neighbors::detach(G2Node::Ptr p)
{
	ip::Address addr = p->info().endpoint.address;
	verb2::g2 << "Terminating connection to hub " << addr << std::endl;
	hubs_.erase(addr);
}

void Neighbors::dispatch(const g2::Packet& packet) const
{
	for(Nodes::const_iterator i = hubs_.begin(); i != hubs_.end(); ++i)
		i->second->send(packet);
}

ip::Endpoint Neighbors::randomHub() const
{
	if(hubs_.empty()) return ip::Endpoint();

	Nodes::const_iterator i = hubs_.begin();
	std::advance(i, rand() % hubs_.size());

	return i->second->info().endpoint;
}

void Neighbors::send(ip::Address addr, const Packet& pk) const
{
	Nodes::const_iterator i = hubs_.find(addr);

	if(i == hubs_.end()) 
		throw std::runtime_error("Node not found");

	i->second->send(pk);
}

void Neighbors::shutdown()
{
	for(Nodes::iterator i = hubs_.begin(); i != hubs_.end(); ++i)
		i->second->close();
	hubs_.clear();
}

void Neighbors::tick()
{
	Nodes tmp = hubs_;
	for(Nodes::iterator i = tmp.begin(); i != tmp.end(); ++i)
	{
		G2Node::Ptr p = i->second;
		p->tick();
	}
}

bool Neighbors::isConnected(ip::Address addr) const
{
	return hubs_.find(addr) != hubs_.end();
}

} //namespace g2

