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

#include "g2net.hpp"
#include "netclient.hpp"
#include "verbose.hpp"
#include "discovery.hpp"
#include "settings.hpp"
#include "g2node.hpp"
#include "debug.hpp"
#include "misc.hpp"
#include "g2packet.hpp"
#include "identity.hpp"
#include "transceiver.hpp"
#include <boost/bind/apply.hpp>
#include <iostream>
#include "misc.hpp"

extern Verbose verb;
extern Settings settings;

G2Net::G2Net(ba::io_service& io, const ba::ip::tcp::endpoint& endpoint):
	io_(io), 
	acceptor_(io, endpoint), 
	timer_(io, boost::posix_time::seconds(1)), 
	pTransceiver_(new Transceiver(io, *this, endpoint.port())),
	extcount_(0)
{
	NetClientPtr pNewClient(new NetClient(io, *this));	

	acceptor_.async_accept(pNewClient->Socket(), 
			boost::bind(&G2Net::OnAccept, this, pNewClient, 
				ba::placeholders::error));

	timer_.async_wait(boost::bind(&G2Net::OnTimer, this));
	if(hubCache.Load())
		verb.adv << hubCache.Size() << " hub(s) loaded" << verb.flush;
	selfInfo_.endpoint.port = endpoint.port();
	selfInfo_.guid.Generate();
	selfInfo_.vendor = Ident::vid;
	//myConnection_ = UNKNOWN;
	periodConnType_.SetSeconds(15);
}

G2Net::~G2Net()
{
	delete pTransceiver_;
	pTransceiver_ = 0;
}

Net::Endpoint G2Net::RandomHub() const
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

	if(hubCache.Size() < 10 && !pDiscovery_)
		pDiscovery_ = DiscoveryPtr(new Discovery(io_, hubCache));

	if(hubs_.size() < settings.net.maxHubs)
		ConnectMoreHubs();

	if(periodConnType_.Set())
	{
		G2::Packet pi(G2::PacketType::PI);
		G2::PacketsContainer::iterator i = pi.packets.add(G2::PacketType::UDP);
		i->payload.write_pod(selfInfo_.endpoint.ip.value);
		i->payload.write_pod(settings.net.listenPort);
		std::cout << "PINGING" << std::endl;
		if(extcount_ > 0) --extcount_; //each PI decreases rating by 1
		Dispatch(pi);
	}

	timer_.expires_from_now(boost::posix_time::seconds(1));
	timer_.async_wait(boost::bind(&G2Net::OnTimer, this));
}

void G2Net::Dispatch(const G2::Packet& packet)
{
	for(AddressedNodes::iterator i = hubs_.begin(); i != hubs_.end(); ++i)
		i->second->Send(packet);
}

void G2Net::OnPacket(const G2::Packet& packet, Net::Endpoint ep, Net::Protocol::Type proto)
{
	DefaultPacketHandler(packet, ep, proto);
	Handlers::iterator i = handlers_.find(packet.type);
	if(i != handlers_.end())
		std::for_each(i->second.begin(), i->second.end(), 
				boost::bind(boost::apply<void>(), _1, packet, ep, proto));
}

void G2Net::DefaultPacketHandler(const G2::Packet& packet, Net::Endpoint ep, Net::Protocol::Type proto)
{
	std::cout << "GOT " << (proto == Net::Protocol::TCP ? "TCP" : "UDP" ) << " PACKET: " << StaticName::ToString(packet.type) << std::endl;
	switch(packet.type)
	{
		case G2::PacketType::PO:
		{
			packet.Print();

			if(packet.packets.contains(G2::PacketType::RELAY) && 
					proto == Net::Protocol::UDP && extcount_ < 100) 
			{
				if(extcount_ == 0) 
					verb.adv << "Yoopy! I'm not firewalled." << verb.flush;
				extcount_ += 2; //each UDP PO increases rating by 2
			}
			break;
		}
		case G2::PacketType::QKA:
		{
			if(proto == Net::Protocol::UDP)
			assert(!"qka");
		}
	}
}

void G2Net::Send(const G2::Packet& packet, Net::Endpoint endpoint, Net::Protocol::Type proto)
{
	if(proto == Net::Protocol::UDP)
		pTransceiver_->Send(packet, endpoint);
	else if(hubs_.find(endpoint) != hubs_.end())
		hubs_[endpoint]->Send(packet);
}

void G2Net::ConnectMoreHubs()
{
	const uint needHubs = settings.net.maxHubs - hubs_.size();
	const uint amplifier = 5;
	uint needConnectors = needHubs * amplifier;
	needConnectors = needConnectors > connectors_.size() ? 
		needConnectors - connectors_.size() : 0;
	typedef std::vector<Net::Endpoint> EndpointsContainer;
	EndpointsContainer endpoints;

	hubCache.Dump(std::back_inserter(endpoints), 
			boost::bind(&HubInfo::endpoint, _1), 
			settings.net.maxHubs * amplifier);

	for(std::size_t i = 0; needConnectors && i < endpoints.size(); ++i)
	{
		const Net::Endpoint ep = endpoints[i];
		if(hubs_.find(ep) == hubs_.end() && 
				connectors_.find(ep) == connectors_.end())
		{
			verb.adv << "Connecting to node " << ep.ToString() << verb.flush;
			connectors_[ep] = G2NodePtr(new G2Node(io_, *this, ep));
			--needConnectors;
		}
	}
}

void G2Net::Detach(Net::Endpoint ep)
{
	verb.adv << "Terminating connection " << ep.ToString() << verb.flush;
	hubCache.Remove(ep);
	assert(hubs_.find(ep) != hubs_.end() || connectors_.find(ep) != connectors_.end());
	hubs_.erase(ep);
	connectors_.erase(ep);
	//io_.post(boost::bind(&G2Net::ActualDetach, this, endpoint));
}

void G2Net::OnHub(Net::Endpoint endpoint)
{
	assert(hubs_.find(endpoint) == hubs_.end());
	assert(connectors_.find(endpoint) != connectors_.end());
	
	hubs_[endpoint] = connectors_[endpoint];
	connectors_.erase(endpoint);

	if(hubs_.size() >= settings.net.maxHubs)
	{
		for(AddressedNodes::iterator i = connectors_.begin(); 
				i != connectors_.end(); ++i)
			i->second->Close();
	}
}

bool G2Net::IsDirect()
{
	return settings.net.directAble == Settings::YES || 
		(settings.net.directAble == Settings::AUTO && extcount_);
}

void G2Net::OnAccept(NetClientPtr pClient, const bs::error_code& error)
{
	verb.bas << "OnAccept()" << verb.flush;
	NetClientPtr pNewClient(new NetClient(io_, *this));	

	acceptor_.async_accept(pNewClient->Socket(), 
			boost::bind(&G2Net::OnAccept, this, pNewClient, 
				ba::placeholders::error));
}

NodeInfo G2Net::SelfInfo()
{
	return selfInfo_;
}

void G2Net::OnMyIp(Net::IpAddress ip)
{
	if(selfInfo_.endpoint.ip != ip)
		verb.adv << "Resolved self IP: " << ip.ToString() << verb.flush;
	selfInfo_.endpoint.ip = ip;
}
