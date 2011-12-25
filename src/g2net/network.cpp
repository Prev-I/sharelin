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

#include "network.hpp"
#include "manager.hpp"
#include "g2node.hpp"
#include "foreach.hpp"
#include "transceiver.hpp"
#include "neighbors.hpp"
#include "hubcache.hpp"
#include "firewalldetector.hpp"

namespace g2 {

Network::Network():
	pManager_(new g2::Manager)
{
}

Network::~Network()
{
}

void Network::debug()
{
}

void Network::start()
{
	pManager_->start();
}

bool Network::online() const
{
	return pManager_->neighbors()->countHubs();
}

ip::Endpoint Network::randomHub() const
{
	return pManager_->hubCache()->random().endpoint;
}

ip::Endpoint Network::randomNeighborHub() const
{
	return pManager_->neighbors()->randomHub();
}

bool Network::isConnected(ip::Address addr) const
{
	return pManager_->neighbors()->isConnected(addr);
}

void Network::sendUdp(ip::Endpoint ep, const g2::Packet& pk)
{
	pManager_->transceiver()->send(ep, pk);
}

void Network::sendTcp(ip::Address addr, const g2::Packet& pk)
{
	pManager_->neighbors()->send(addr, pk);
}

void Network::discovered(ip::Endpoint ep, std::time_t t)
{
	pManager_->touch(ep, t);
}

void Network::tick()
{
	pManager_->tick();
}

void Network::shutdown()
{
	pManager_->shutdown();
}

ip::Endpoint Network::selfEndpoint() const
{
	return pManager_->selfEndpoint();
}

bool Network::firewalled() const
{
	return pManager_->firewallDetector()->firewalled();
}

Endpoints Network::getNeighbors() const
{
	std::vector <G2Node::Ptr> nodes;
	pManager_->neighbors()->dump(std::back_inserter(nodes));

	Endpoints v;
	foreach(G2Node::Ptr p, nodes)
		v.push_back(p->info().endpoint);
	return v;
}

Endpoints Network::getConnectors() const
{
	std::vector <g2::Connector::Ptr> nodes;
	pManager_->connectors()->dump(std::back_inserter(nodes));

	Endpoints v;
	foreach(g2::Connector::Ptr p, nodes)
		v.push_back(p->endpoint());
	return v;
}

NodeInfoEx Network::getNeighborInfo(ip::Address addr) const
{
	const G2Node::Ptr p = pManager_->neighbors()->get(addr);
	return g2::NodeInfoEx(p->info(), p->stats());
}

ConnectorInfo Network::getConnectorInfo(ip::Address addr) const
{
	const Connector::Ptr p = pManager_->connectors()->get(addr);
	return p->info();
}

} // namespace g2
