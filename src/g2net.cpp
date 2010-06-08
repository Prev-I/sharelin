/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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
#include "gatekeeper.hpp"
#include "verbose.hpp"
#include "discovery.hpp"
#include "settings.hpp"
#include "g2node.hpp"
#include "g2packet.hpp"
#include "identity.hpp"
#include "transceiver.hpp"
#include <boost/bind/apply.hpp>
#include <iostream>
#include "application.hpp"
#include "hubcache.hpp"

G2Net::G2Net(Application& app):
	app_(app),
	acceptor_(app_.io, ba::ip::tcp::v4()), 
	pTransceiver_(new Transceiver(app_)),
	extcount_(0),
	periodConnType_(Time::Seconds(60)),
	periodNodesTimer_(Time::Seconds(5))
{

}

void G2Net::Start()
{
	const uint port = app_.pSettings->net.listenPort;

	acceptor_.bind(ba::ip::tcp::endpoint(ba::ip::tcp::v4(), port));
	acceptor_.listen();

	Gatekeeper::Ptr pGatekeeper = Gatekeeper::Ptr(new Gatekeeper(app_));
	acceptor_.async_accept(pGatekeeper->Socket(), boost::bind(&G2Net::OnAccept, this, pGatekeeper, ba::placeholders::error));

	selfInfo_.endpoint.port = port;
	selfInfo_.guid.Generate();
	selfInfo_.vendor = Ident::vid;

	pTransceiver_->Start(port);
	verb.bas << "Accepting connections on port: " << port << verb.flush;
}

G2Net::~G2Net()
{
	delete pTransceiver_;
	pTransceiver_ = 0;
}

void G2Net::Detach(Gatekeeper::Ptr p)
{
	gatekeepers_.erase(p);
}

ip::Endpoint G2Net::RandomHub() const
{
	if(hubs_.empty())
		throw Error("No hubs");

	std::size_t n = rand() % hubs_.size();
	AddressedNodes::const_iterator i = hubs_.begin();
	while(n --> 0) ++i;

	return i->first;
}

void G2Net::OnTimer()
{
	if(pDiscovery_ && !pDiscovery_->Active())
		pDiscovery_.reset();

	if(app_.pHubCache->Size() < 10 && !pDiscovery_)
		pDiscovery_ = DiscoveryPtr(new Discovery(app_));

	if(hubs_.size() < app_.pSettings->net.maxHubs && connectors_.size() < 10)
		ConnectMoreHubs();

	if(periodConnType_.Set())
	{
		verb.bas << "Pinging neighbors" << verb.flush;
		g2::Packet pi;
		g2::Writer w(pi);

		w.Begin(g2::PI);
		w.Begin(g2::UDP);
		w.Pod(selfInfo_.endpoint.address.value);
		w.Pod(app_.pSettings->net.listenPort);
		w.Close(g2::UDP);
		w.Close(g2::PI);
		if(extcount_ > 0) --extcount_;

		Dispatch(pi);

		/*
		G2::Packet pi(G2::PacketType::PI);
		G2::PacketsContainer::iterator i = pi.packets.add(G2::PacketType::UDP);
		i->payload.write_pod(selfInfo_.endpoint.address.value);
		i->payload.write_pod(app_.pSettings->net.listenPort);
		if(extcount_ > 0) --extcount_; //each PI decreases rating by 1
		Dispatch(pi);
		*/
	}

	if(periodNodesTimer_.Set())
	{
		typedef std::vector<G2NodePtr> NodesVector;
		NodesVector nodes;
		nodes.reserve(hubs_.size() + connectors_.size());
		for(AddressedNodes::iterator i = hubs_.begin(); i != hubs_.end(); ++i)
			nodes.push_back(i->second);
		for(AddressedNodes::iterator i = connectors_.begin(); i != connectors_.end(); ++i)
			nodes.push_back(i->second);
		for(uint i = 0; i < nodes.size(); ++i)
			nodes[i]->OnTimer();
	}
}

void G2Net::Dispatch(const g2::Packet& packet)
{
	for(AddressedNodes::iterator i = hubs_.begin(); i != hubs_.end(); ++i)
		i->second->Send(packet);
}

void G2Net::OnPacket(const g2::Packet& packet, ip::Endpoint ep, ip::protocol::Type proto)
{
	//std::cout << "GOT " << (proto == ip::Protocol::TCP ? "TCP" : "UDP" ) << " PACKET: " << StaticName::ToString(packet.type) << std::endl;
	DefaultPacketHandler(packet, ep, proto);
	g2::Reader r(packet);
	Handlers::iterator i = handlers_.find(r.Type());
	if(i != handlers_.end())
		std::for_each(i->second.begin(), i->second.end(), 
				boost::bind(boost::apply<void>(), _1, packet, ep, proto));
}

void G2Net::DefaultPacketHandler(const g2::Packet& packet, ip::Endpoint ep, ip::protocol::Type proto)
{
	g2::Reader r(packet);
	switch(r.Type())
	{
		case g2::PO:
		{
			if(r.Contains(g2::RELAY) && proto == ip::protocol::UDP && extcount_ < 100) 
			{
				if(extcount_ == 0) 
					verb.bas << "Yoopy! I'm not firewalled." << verb.flush;
				extcount_ += 2; //each UDP PO increases rating by 2
			}
			break;
		}
		case g2::QKA:
		{
			//if(proto == IP::Protocol::UDP)
			//assert(!"qka");
		}
	}
}

void G2Net::Send(const g2::Packet& packet, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	if(proto == ip::protocol::UDP)
		pTransceiver_->Send(packet, endpoint);
	else if(hubs_.find(endpoint) != hubs_.end())
		hubs_[endpoint]->Send(packet);
}

void G2Net::ConnectMoreHubs()
{
	const uint needHubs = app_.pSettings->net.maxHubs - hubs_.size();
	const uint amplifier = 5;
	uint needConnectors = needHubs * amplifier;
	needConnectors = needConnectors > connectors_.size() ? 
		needConnectors - connectors_.size() : 0;
	typedef std::vector<ip::Endpoint> EndpointsContainer;
	EndpointsContainer endpoints;

	app_.pHubCache->Dump(std::back_inserter(endpoints), 
			boost::bind(&HubInfo::endpoint, _1), 
			app_.pSettings->net.maxHubs * amplifier);

	for(std::size_t i = 0; needConnectors && i < endpoints.size(); ++i)
	{
		const ip::Endpoint ep = endpoints[i];
		if(hubs_.find(ep) == hubs_.end() && 
				connectors_.find(ep) == connectors_.end())
		{
			verb.adv << "Connecting to node " << ep.ToString() << verb.flush;
			connectors_[ep] = G2NodePtr(new G2Node(app_, ep));
			--needConnectors;
		}
	}
}

void G2Net::Detach(ip::Endpoint ep)
{
	verb.adv << "Terminating connection " << ep.ToString() << verb.flush;
	app_.pHubCache->Remove(ep);
	assert(hubs_.find(ep) != hubs_.end() || connectors_.find(ep) != connectors_.end());
	hubs_.erase(ep);
	connectors_.erase(ep);
	//io_.post(boost::bind(&G2Net::ActualDetach, this, endpoint));
}

void G2Net::OnHub(ip::Endpoint endpoint)
{
	verb.bas << "Connected to G2 hub " << endpoint.ToString() << verb.flush;
	assert(hubs_.find(endpoint) == hubs_.end());
	assert(connectors_.find(endpoint) != connectors_.end());
	
	hubs_[endpoint] = connectors_[endpoint];
	connectors_.erase(endpoint);

	if(hubs_.size() >= app_.pSettings->net.maxHubs)
	{
		for(AddressedNodes::iterator i = connectors_.begin(); 
				i != connectors_.end(); ++i)
			i->second->Close();
		connectors_.clear();
	}
}

bool G2Net::IsDirect()
{
	if(selfInfo_.endpoint.Empty()) return false;

	return app_.pSettings->net.directAble == Settings::YES || 
		(app_.pSettings->net.directAble == Settings::AUTO && extcount_);
}

void G2Net::OnAccept(Gatekeeper::Ptr p, const bs::error_code& error)
{
	gatekeepers_.insert(p);
	p->Start();
	Gatekeeper::Ptr pGatekeeper = Gatekeeper::Ptr(new Gatekeeper(app_));
	acceptor_.async_accept(pGatekeeper->Socket(), boost::bind(&G2Net::OnAccept, this, pGatekeeper, ba::placeholders::error));
}

NodeInfo G2Net::SelfInfo()
{
	return selfInfo_;
}

void G2Net::OnMyIp(ip::Address addr)
{
	if(selfInfo_.endpoint.address != addr)
		verb.bas << "Resolved self IP: " << addr.ToString() << verb.flush;
	selfInfo_.endpoint.address = addr;
}
