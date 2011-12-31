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

#include <boost/bind.hpp>

#include "hubs.hpp"
#include "../verb.hpp"
#include "../g2net.hpp"
#include "packethandler.hpp"
#include "manager.hpp"
#include "foreach.hpp"

using boost::bind;

namespace g2 {

Hubs::Hubs(Manager& manager): 
	manager_(manager) 
{
}

Node::Ptr Hubs::get(ip::Address addr) const
{
	return nodes_.get(addr);
}

void Hubs::onPacket(const g2::Packet& pk, const ip::Endpoint& e)
{
	manager_.packetHandler()->handle(pk, e, ip::protocol::TCP);
}

void Hubs::attach(Node::Ptr p)
{
	nodes_.attach(p->info().endpoint.address, p);
}

void Hubs::detach(Node::Ptr p)
{
	ip::Address addr = p->info().endpoint.address;
	verb2::g2 << "Terminating connection to hub " << addr << std::endl;
	nodes_.detach(addr);
}

void Hubs::dispatch(const g2::Packet& packet)
{
	nodes_.apply(bind(&Node::send, _1, packet));
}

ip::Endpoint Hubs::randomNode() const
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
	nodes_.apply(bind(&Node::close, _1));
	nodes_.clear();
}

void Hubs::tick()
{
	nodes_.apply(bind(&Node::tick, _1));
}

bool Hubs::isConnected(ip::Address addr) const
{
	return nodes_.isConnected(addr);
}

} //namespace g2

