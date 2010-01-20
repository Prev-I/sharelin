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

extern Verbose verb;
extern Settings settings;

G2Net::G2Net(ba::io_service& io, const ba::ip::tcp::endpoint& endpoint):
	io_(io), 
	acceptor_(io, endpoint), 
	timer_(io, boost::posix_time::seconds(1)), 
	pTransceiver_(new Transceiver(io, *this, endpoint.port()))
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
}

G2Net::~G2Net()
{
	delete pTransceiver_;
	pTransceiver_ = 0;
}

void G2Net::OnTimer()
{
	if(pDiscovery_ && !pDiscovery_->Active())
		pDiscovery_.reset();

	if(hubCache.Size() < 10 && !pDiscovery_)
		pDiscovery_ = DiscoveryPtr(new Discovery(io_, hubCache));

	if(g2hubs_.size() < settings.net.maxHubs)
		ConnectMoreHubs();

	timer_.expires_from_now(boost::posix_time::seconds(1));
	timer_.async_wait(boost::bind(&G2Net::OnTimer, this));
}

void G2Net::OnPacket(const G2::Packet& packet, Net::Endpoint ep, Net::Protocol::Type proto)
{
	Handlers::iterator i = handlers_.find(packet.type);
	if(i != handlers_.end())
		std::for_each(i->second.begin(), i->second.end(), 
				boost::bind(boost::apply<void>(), _1, packet, ep, proto));
}

void G2Net::ConnectMoreHubs()
{
	const uint needHubs = settings.net.maxHubs - g2hubs_.size();
	const uint amplifier = 5;
	uint needConnectors = needHubs * amplifier;
	needConnectors = needConnectors > g2connectors_.size() ? 
		needConnectors - g2connectors_.size() : 0;
	typedef std::vector<Net::Endpoint> EndpointsContainer;
	EndpointsContainer endpoints;

	hubCache.Dump(std::back_inserter(endpoints), 
			boost::bind(&HubInfo::endpoint, _1), 
			settings.net.maxHubs * amplifier);

	for(std::size_t i = 0; needConnectors && i < endpoints.size(); ++i)
	{
		const Net::Endpoint ep = endpoints[i];
		if(g2hubs_.find(ep) == g2hubs_.end() && 
				g2connectors_.find(ep) == g2connectors_.end())
		{
			verb.adv << "Connecting to node " << ep.ToString() << verb.flush;
			g2connectors_[ep] = G2NodePtr(new G2Node(io_, *this, ep));
			--needConnectors;
		}
	}
}

void G2Net::Detach(Net::Endpoint ep)
{
	verb.adv << "Terminating connection " << ep.ToString() << verb.flush;
	hubCache.Remove(ep);
	assert(g2hubs_.find(ep) != g2hubs_.end() || g2connectors_.find(ep) != g2connectors_.end());
	g2hubs_.erase(ep);
	g2connectors_.erase(ep);
	//io_.post(boost::bind(&G2Net::ActualDetach, this, endpoint));
}

void G2Net::OnG2Hub(G2NodePtr p)
{
	ASSERT(g2hubs_.find(p->Info().endpoint) == g2hubs_.end());
	g2hubs_[p->Info().endpoint] = p;
	if(g2hubs_.size() >= settings.net.maxHubs)
	{
		for(AddressedNodes::iterator i = g2connectors_.begin(); 
				i != g2connectors_.end(); ++i)
			i->second->Close();
		//g2connectors_.clear();
	}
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
