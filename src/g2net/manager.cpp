/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov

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

#include "manager.hpp"
#include "foreach.hpp"
#include "discovery.hpp"
#include "../settings.hpp"
#include "g2node.hpp"
#include "../g2packet.hpp"
#include "transceiver.hpp"
#include "../app.hpp"
#include "hubcache.hpp"
#include "../share.hpp"
#include "../g2tools.hpp"
#include "debug.hpp"
#include "g2connector_impl.hpp"
#include "../gate.hpp"
#include "g2node_impl.hpp"
#include "util.hpp"
#include "../verb.hpp"
//#include "../search/criteria.hpp"
//#include "../search/defs.hpp"
//#include "../search/manager.hpp"
#include "packethandler.hpp"
#include "../appdefs.hpp"
#include "neighbors.hpp"
#include "firewalldetector.hpp"

using util::since;
using util::now;

namespace {

const std::time_t FIREWALL_TEST_PERIOD = 20;

} //namespace

namespace g2 {

Manager::Manager():
	pTransceiver_(new Transceiver(*this)),
	firewalled_(true),
	tsFirewall_(0),
	periodNodesTimer_(boost::posix_time::seconds(5)),
	periodConnect_(boost::posix_time::millisec(250)),
	pConnectors_(new Connectors),
	pHubCache_(new HubCache),
	pDiscovery_(new Discovery(*this)),
	pHandler_(new PacketHandler(*this)),
	pNeighbors_(new Neighbors(*this)),
	pFirewallDetector_(new FirewallDetector(*this))
{
}

Manager::~Manager()
{
}

void Manager::debug()
{
}

void Manager::shutdown()
{
	if (!pHubCache_->save(app::hubsFile()))
		verb1::net << "Couldn't save hub cache to " << app::hubsFile() << std::endl;

	pNeighbors_->shutdown();
	pConnectors_->closeAll();
	pTransceiver_->shutdown();
	pDiscovery_->shutdown();
}

PacketHandler* Manager::packetHandler() const
{
	return pHandler_.get();
}

Manager::Connectors* Manager::connectors() const 
{
	return pConnectors_.get();
}

Neighbors* Manager::neighbors() const
{
	return pNeighbors_.get();
}

Transceiver* Manager::transceiver() const
{
	return pTransceiver_.get();
}

HubCache* Manager::hubCache() const
{
	return pHubCache_.get();
}

void Manager::start()
{
	if (!pHubCache_->load(app::hubsFile()))
		verb1::net << "Couldn't load hub cache from " << app::hubsFile() << std::endl;

	const uint port = app::settings()->net.listenPort;
	endpoint_.port = port;

	pTransceiver_->Start(port);
	pDiscovery_->start();
}

void Manager::onPacketPO(const g2::Packet& packet, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	g2::Reader r(packet);
	if(r.contains(g2::RELAY) && proto == ip::protocol::UDP)
		firewalled_ = false;
}

void Manager::touch(ip::Endpoint e, std::time_t t)
{
	pHubCache_->touch(e, t);
}

void Manager::detach(Connector::Ptr p)
{
	pConnectors_->detach(p);
}

void Manager::testFirewall()
{
	ip::Endpoint e = neighbors()->randomHub();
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

void Manager::tick()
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

void Manager::dispatch(const g2::Packet& packet) const
{
	pNeighbors_->dispatch(packet);
}

void Manager::sendTcp(ip::Address addr, const g2::Packet& pk) const
{
	pNeighbors_->send(addr, pk);
}

void Manager::sendUdp(ip::Endpoint endpoint, const g2::Packet& packet)
{
	pTransceiver_->send(endpoint, packet);
}

void Manager::ConnectRandomHub()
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
		Connector::Ptr p(new ConnectorImpl(*this));
		p->start(e);
		pConnectors_->attach(p);
	}
}

void Manager::selfAddress(ip::Address addr)
{
	if(endpoint_.empty())
		verb1::g2 << "Discovered self address: " << addr << std::endl;
	endpoint_.address = addr;
}

void Manager::hubConnected(Connector::Ptr pConnector)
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

bool Manager::firewalled() const
{
	const Settings::Storage* p = app::settings();

	if (endpoint_.empty()) return true;
	if (p->net.firewalled == Settings::YES) return true;
	if (p->net.firewalled == Settings::NO) return false;

	return firewalled_;
}

} // namespace g2
