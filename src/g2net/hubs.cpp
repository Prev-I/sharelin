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

#include "hubs.hpp"
#include "../verb.hpp"
#include "../g2net.hpp"
#include "packethandler.hpp"
#include "manager.hpp"
#include "foreach.hpp"

namespace g2 {

Hubs::Hubs(Manager& manager): 
	manager_(manager) 
{
}

G2Node::Ptr Hubs::get(ip::Address addr) const
{
	return nodes_.get(addr);
}

void Hubs::onPacket(const g2::Packet& pk, const ip::Endpoint& e)
{
	manager_.packetHandler()->handle(pk, e, ip::protocol::TCP);
}

void Hubs::attach(G2Node::Ptr p)
{
	nodes_.attach(p->info().endpoint.address, p);
}

void Hubs::detach(G2Node::Ptr p)
{
	ip::Address addr = p->info().endpoint.address;
	verb2::g2 << "Terminating connection to hub " << addr << std::endl;
	nodes_.detach(addr);
}

void Hubs::dispatch(const g2::Packet& packet)
{
	foreach(G2Node& node, nodes_)
		node.send(packet);
}

ip::Endpoint Hubs::randomHub() const
{
	if(nodes_.empty()) return ip::Endpoint();

	Hubs::const_iterator i = nodes_.begin();
	std::advance(i, rand() % nodes_.count());

	return i->info().endpoint;
}

void Hubs::send(ip::Address addr, const Packet& pk)
{
	nodes_.get(addr)->send(pk);
}

void Hubs::shutdown()
{
	for(Hubs::iterator i = nodes_.begin(); i != nodes_.end(); ++i)
		i->close();
	nodes_.clear();
}

void Hubs::tick()
{
	Nodes tmp = nodes_;
	for(Hubs::iterator i = tmp.begin(); i != tmp.end(); ++i)
		i->tick();
}

bool Hubs::isConnected(ip::Address addr) const
{
	return nodes_.isConnected(addr);
}

} //namespace g2

