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

#include <iterator>

#include <boost/bind/apply.hpp>

#include "g2net.hpp"
#include "foreach.hpp"
#include "gatekeeper.hpp"
#include "discovery.hpp"
#include "settings.hpp"
#include "g2net/g2node.hpp"
#include "g2packet.hpp"
#include "g2net/transceiver.hpp"
#include "app.hpp"
#include "g2net/hubcache.hpp"
#include "share.hpp"
#include "g2tools.hpp"
#include "debug.hpp"
#include "connectionmanager.hpp"
#include "g2net/g2connector_impl.hpp"
#include "gate.hpp"
#include "g2net/g2node_impl.hpp"
#include "util.hpp"
#include "verb.hpp"
#include "search/criteria.hpp"
#include "search/defs.hpp"
#include "search/manager.hpp"
#include "g2net/packethandler.hpp"
#include "appdefs.hpp"
#include "g2net/neighbors.hpp"

using util::since;
using util::now;

namespace {

const std::time_t FIREWALL_TEST_PERIOD = 20;

} //namespace

G2Net::G2Net():
	pTransceiver_(new Transceiver(app::io())),
	firewalled_(true),
	tsFirewall_(0),
	periodNodesTimer_(boost::posix_time::seconds(5)),
	periodConnect_(boost::posix_time::millisec(250)),
	pConnectors_(new G2Connectors),
	pHubCache_(new HubCache),
	pDiscovery_(new Discovery(app::io(), *this)),
	pHandler_(new PacketHandler),
	pNeighbors_(new g2::Neighbors(*this))
{
}

G2Net::~G2Net()
{
}

g2::NodeInfoEx G2Net::getNeighborInfo(ip::Address addr) const
{
	const G2Node::Ptr p = pNeighbors_->get(addr);
	return g2::NodeInfoEx(p->info(), p->stats());
}

g2::ConnectorInfo G2Net::getConnectorInfo(ip::Address addr) const
{
	const G2Connector::Ptr p = pConnectors_->get(addr);
	return p->info();
}

G2Net::Endpoints G2Net::getNeighbors() const
{
	std::vector <G2Node::Ptr> nodes;
	pNeighbors_->dump(std::back_inserter(nodes));

	Endpoints v;
	foreach(G2Node::Ptr p, nodes)
		v.push_back(p->info().endpoint);
	return v;
}

G2Net::Endpoints G2Net::getConnectors() const
{
	std::vector <G2Connector::Ptr> nodes;
	pConnectors_->dump(std::back_inserter(nodes));

	Endpoints v;
	foreach(G2Connector::Ptr p, nodes)
		v.push_back(p->endpoint());
	return v;
}

void G2Net::debug()
{
}

bool G2Net::online() const
{
	return pNeighbors_->countHubs();
}

void G2Net::Shutdown()
{
	if (!pHubCache_->save(app::hubsFile()))
		verb1::net << "Couldn't save hub cache to " << app::hubsFile() << std::endl;

	pNeighbors_->shutdown();
	pConnectors_->closeAll();
	pTransceiver_->shutdown();
	pDiscovery_->shutdown();
}

bool G2Net::isConnected(ip::Address addr) const
{
	return pNeighbors_->isConnected(addr);
}

void G2Net::Start()
{
	if (!pHubCache_->load(app::hubsFile()))
		verb1::net << "Couldn't save hub cache from " << app::hubsFile() << std::endl;

	const uint port = app::settings()->net.listenPort;
	endpoint_.port = port;

	pTransceiver_->Start(port);
	pDiscovery_->start();
}

void G2Net::onPacketPO(const g2::Packet& packet, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	g2::Reader r(packet);
	if(r.contains(g2::RELAY) && proto == ip::protocol::UDP)
		firewalled_ = false;
}

void G2Net::onPacketPUSH(const g2::Packet& pk, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	verb2::g2 << "Got push from " << endpoint << std::endl;
	g2::Reader r(pk);
	Guid guid;
	while (r.next())
	{
		if(r.type() == g2::TO)
		{
			g2::Reader rc(r.child(), g2::Reader::payload);
			rc.read(guid.bytes(), 16);
		}
	}

	if(guid != app::guid())
	{
		verb2::g2 << "Pushed wrong guid from " << endpoint << std::endl;
		return;
	}

	ip::Endpoint e;
	e.address = r.pod<uint32>();
	e.port = r.pod<uint16>();

	app::gate()->push(e);
}

void G2Net::discovered(ip::Endpoint e, std::time_t t)
{
	pHubCache_->touch(e, t);
}

void G2Net::Detach(G2Connector::Ptr p)
{
	pConnectors_->detach(p);
}

ip::Endpoint G2Net::randomNeighborHub() const
{
	return pNeighbors_->randomHub();
}

ip::Endpoint G2Net::randomHub() const
{
	return pHubCache_->random().endpoint;
}

void G2Net::testFirewall()
{
	ip::Endpoint e = randomNeighborHub();
	if (e.empty()) return;

	verb2::g2 << "Checking if we are firewalled via " << e.address << std::endl;
	g2::Packet pi;
	g2::Writer w(pi);

	w.Begin(g2::PI);
	w.Begin(g2::UDP);
	w.Pod(endpoint_.address.value);
	w.Pod(endpoint_.port);
	w.Close(g2::UDP);
	w.Close(g2::PI);

	pNeighbors_->send(e.address, pi);

	tsFirewall_ = now();
}

void G2Net::OnTimer()
{
	pDiscovery_->tick();

	const bool mayConnect = 
		pNeighbors_->countHubs() < app::settings()->net.maxHubs &&
		pConnectors_->count() < 10 &&
		periodConnect_.set();

	if(mayConnect) ConnectRandomHub();

	if(periodNodesTimer_.set())
		pNeighbors_->tick();

	if (firewalled_ && since(tsFirewall_) > FIREWALL_TEST_PERIOD) testFirewall();
}

void G2Net::dispatch(const g2::Packet& packet) const
{
	pNeighbors_->dispatch(packet);
}

void G2Net::onPacket(const g2::Packet& packet, ip::Endpoint ep, ip::protocol::Type proto)
{
	if(proto == ip::protocol::TCP)
		pHubCache_->touch(ep.address, util::now());

	pHandler_->handle(packet, ep, proto);
}

void G2Net::sendTcp(ip::Address addr, const g2::Packet& pk) const
{
	pNeighbors_->send(addr, pk);
}

void G2Net::sendUdp(ip::Endpoint endpoint, const g2::Packet& packet)
{
	pTransceiver_->Send(packet, endpoint);
}

void G2Net::ConnectRandomHub()
{
	const g2::HubInfo hub = pHubCache_->random();

	const ip::Endpoint e = hub.endpoint;

	if (e.empty()) 
	{
		pDiscovery_->discover();
		return;
	}


	const bool connected = pNeighbors_->isConnected(e.address) || pConnectors_->isConnected(e.address);

	if( !connected)
	{
		G2Connector::Ptr p(new G2ConnectorImpl);
		p->start(e);
		pConnectors_->attach(p);
	}
}

void G2Net::selfAddress(ip::Address addr)
{
	if(endpoint_.empty())
		verb1::g2 << "Discovered self address: " << addr << std::endl;
	endpoint_.address = addr;
}

void G2Net::OnHubConnected(G2Connector::Ptr pConnector)
{
	verb1::g2 << "Connected to G2 hub " << pConnector->info().endpoint << " (" << pConnector->info().agent << ")" << std::endl;

	const ip::Endpoint endpoint = pConnector->info().endpoint;
	const ip::Address address = endpoint.address;
	
	pConnectors_->detach(pConnector);

	assert(!pNeighbors_->isConnected(address));
	assert(!pConnectors_->isConnected(address));

	try
	{
		G2Node::Ptr p(new G2NodeImpl(pConnector, *pNeighbors_));
		p->start();
		pNeighbors_->attach(p);
	}
	catch (std::exception& e)
	{
		verb1::g2 << "Couldn't connect to hub " << endpoint << " => " << e.what() << std::endl;
	}

//	handshakes_.erase(address);

	if(pNeighbors_->countHubs() == app::settings()->net.maxHubs)
		pConnectors_->closeAll();
	/*
	{
		for(Handshakes::iterator i = handshakes_.begin(); i != handshakes_.end(); ++i)
			i->second->Close();
		handshakes_.clear();
	}
	*/

}

bool G2Net::firewalled() const
{
	const Settings::Storage* p = app::settings();

	if (endpoint_.empty()) return true;
	if (p->net.firewalled == Settings::YES) return true;
	if (p->net.firewalled == Settings::NO) return false;

	return firewalled_;
}

