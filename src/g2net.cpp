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

#include "g2net.hpp"
#include "g2net/manager.hpp"
#include "g2net/g2node.hpp"
#include "foreach.hpp"
#include "g2net/transceiver.hpp"
#include "g2net/neighbors.hpp"
#include "g2net/hubcache.hpp"

G2Net::G2Net():
	pManager_(new g2::Manager)
{
}

G2Net::~G2Net()
{
}

void G2Net::debug()
{
}

void G2Net::start()
{
	pManager_->start();
}

bool G2Net::online() const
{
	return pManager_->neighbors()->countHubs();
}

ip::Endpoint G2Net::randomHub() const
{
	return pManager_->hubCache()->random().endpoint;
}

ip::Endpoint G2Net::randomNeighborHub() const
{
	return pManager_->neighbors()->randomHub();
}

bool G2Net::isConnected(ip::Address addr) const
{
	return pManager_->neighbors()->isConnected(addr);
}

void G2Net::sendUdp(ip::Endpoint ep, const g2::Packet& pk)
{
	pManager_->transceiver()->send(ep, pk);
}

void G2Net::sendTcp(ip::Address addr, const g2::Packet& pk)
{
	pManager_->neighbors()->send(addr, pk);
}

void G2Net::discovered(ip::Endpoint ep, std::time_t t)
{
	pManager_->touch(ep, t);
}

void G2Net::tick()
{
	pManager_->tick();
}

void G2Net::shutdown()
{
	pManager_->shutdown();
}

ip::Endpoint G2Net::selfEndpoint() const
{
	return pManager_->selfEndpoint();
}

bool G2Net::firewalled() const
{
	return pManager_->firewalled();
}

G2Net::Endpoints G2Net::getNeighbors() const
{
	std::vector <G2Node::Ptr> nodes;
	pManager_->neighbors()->dump(std::back_inserter(nodes));

	Endpoints v;
	foreach(G2Node::Ptr p, nodes)
		v.push_back(p->info().endpoint);
	return v;
}

G2Net::Endpoints G2Net::getConnectors() const
{
	std::vector <g2::Connector::Ptr> nodes;
	pManager_->connectors()->dump(std::back_inserter(nodes));

	Endpoints v;
	foreach(g2::Connector::Ptr p, nodes)
		v.push_back(p->endpoint());
	return v;
}

g2::NodeInfoEx G2Net::getNeighborInfo(ip::Address addr) const
{
	const G2Node::Ptr p = pManager_->neighbors()->get(addr);
	return g2::NodeInfoEx(p->info(), p->stats());
}

g2::ConnectorInfo G2Net::getConnectorInfo(ip::Address addr) const
{
	const g2::Connector::Ptr p = pManager_->connectors()->get(addr);
	return p->info();
}

