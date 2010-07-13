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
#include "discovery.hpp"
#include "settings.hpp"
#include "g2node.hpp"
#include "g2packet.hpp"
#include "identity.hpp"
#include "transceiver.hpp"
#include <boost/bind/apply.hpp>
#include <iostream>
#include "system.hpp"
#include "hubcache.hpp"
#include "sharemanager.hpp"
#include "g2misc.hpp"
#include "searchdefs.hpp"
#include "searchmanager.hpp"

namespace {

const std::time_t FIREWALL_CHECK_PERIOD = 20;

}

void AddUrn( g2::Writer& w, const std::string& prefix, const char* p, uint size)
{
	w.Begin( g2::URN );
	w.Write( prefix );
	w.Pod( char(0) );
	w.Write( p, size );
	w.Close( g2::URN );
}

G2Net::G2Net(ba::io_service& io):
	acceptor_(io, ba::ip::tcp::v4()), 
	pTransceiver_(new Transceiver(io)),
	extcount_(0),
	tsFirewall_(0),
	periodNodesTimer_(Time::Seconds(5))
{

}

void G2Net::Shutdown()
{
	for(AddressedNodes::iterator i = hubs_.begin(); i != hubs_.end(); ++i)
		i->second->Close();
	for(AddressedNodes::iterator i = connectors_.begin(); i != connectors_.end(); ++i)
		i->second->Close();
	hubs_.clear();
	connectors_.clear();
}

void G2Net::Start()
{
	const uint port = System::GetSettings()->net.listenPort;
	endpoint_.port = port;

	ba::socket_base::reuse_address reuse(true);
	acceptor_.set_option(reuse);
	acceptor_.bind(ba::ip::tcp::endpoint(ba::ip::tcp::v4(), port));
	acceptor_.listen();

	Gatekeeper::Ptr pGatekeeper = Gatekeeper::Ptr(new Gatekeeper);
	acceptor_.async_accept(pGatekeeper->Socket(), boost::bind(&G2Net::OnAccept, this, pGatekeeper, ba::placeholders::error));

	pTransceiver_->Start(port);
	System::LogBas() << "Accepting connections on port: " << port << std::endl;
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

void G2Net::CheckFirewall(ip::Endpoint hub)
{
	System::LogAdv() << "Checking if we are firewalled via " << hub << std::endl;
	g2::Packet pi;
	g2::Writer w(pi);

	w.Begin(g2::PI);
	w.Begin(g2::UDP);
	w.Pod(endpoint_.address.value);
	w.Pod(endpoint_.port);
	w.Close(g2::UDP);
	w.Close(g2::PI);

	if(extcount_ > 0) --extcount_;

	Send(pi, hub, ip::protocol::TCP);

	tsFirewall_ = System::Now();
}

void G2Net::OnTimer()
{
	if(hubs_.size() < System::GetSettings()->net.maxHubs && connectors_.size() < 10)
		ConnectMoreHubs();

	if(!hubs_.empty() && System::Now() - tsFirewall_ > FIREWALL_CHECK_PERIOD)
		CheckFirewall(RandomHub());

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
	g2::Reader r(packet);
	//std::cout << "GOT " << (proto == ip::protocol::TCP ? "TCP" : "UDP" ) << " PACKET: " << StaticName::ToString(r.Type()) << std::endl;
	DefaultPacketHandler(packet, ep, proto);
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
					System::LogBas() << "Yoopy! I'm not firewalled." << std::endl;
				extcount_ += 2; //each UDP PO increases rating by 2
			}
			break;
		}
		case g2::QKA:
		{
			//if(proto == IP::Protocol::UDP)
			//assert(!"qka");
			break;
		}
		case g2::Q2:
		{
			OnPacketQ2(packet, ep, proto);
			break;
		}

	}
}

void G2Net::OnPacketQ2(const g2::Packet& packet, ip::Endpoint ep, ip::protocol::Type proto)
{
//	std::cout << "QOT Q2!!!" << std::endl;
	
	Search::Criteria criteria;
	ip::Endpoint returnEndpoint;
	GUID guid;

	g2::Reader r(packet);
	bool searchUrn = false;

	while( r.Next() )
	{
		switch ( r.Type() )
		{
			case g2::UDP: returnEndpoint = ip::Endpoint(r.Pod<uint32>(), r.Pod<uint16>(4)); break;
			case g2::URN:
			{
				searchUrn = true;
				G2::ExtractUrn(r, criteria.sha1, criteria.ttr, criteria.md5, criteria.ed2k);
				break;
			}
		}
	}

	r.Read(guid.Bytes(), 16);

	std::vector< share::ManagedInfo > results;
	if( searchUrn )
	{
		//std::cout << "." << std::flush;
		try 
		{ 
			results.push_back(System::GetShareMgr()->GetByHashes(criteria.sha1, criteria.ttr, criteria.ed2k, criteria.md5) ); 
			System::LogBas() << "Successful hit: " << results.at(0).Name() << std::endl;
		}
		catch (share::NotFound&) {}
	}

	if( results.empty() ) return;
	
	g2::Packet qh;
	g2::Writer w(qh);

	w.Begin( g2::QH2 );
		w.Begin( g2::NA );
			w.Pod(endpoint_.address.value);
			w.Pod(endpoint_.port);
			//std::cout << endpoint << std::endl;
		w.Close( g2::NA );

		w.Begin( g2::GU );
			w.Write( System::Guid().Bytes(), 16 );
		w.Close( g2::GU );

		w.Begin( g2::UPRO );
			w.Begin( g2::NICK );
				w.Write( System::GetSettings()->general.userName );
			w.Close( g2::NICK );
		w.Close( g2::UPRO );	

		for(uint i = 0; i < results.size(); ++i)
		{
			const share::ManagedInfo& inf = results[i];

			w.Begin( g2::H );
			if( !inf.Sha1().Empty() && !inf.Ttr().Empty() )
			{
				Hashes::BP bp( inf.Sha1(), inf.Ttr() );
				AddUrn( w, "bp", bp.Bytes(), Hashes::BP::Size() );
			}
			else if( !inf.Sha1().Empty() )
				AddUrn( w, "sha1", inf.Sha1().Bytes(), Hashes::SHA1::Size() );
			else if( !inf.Ttr().Empty() )
				AddUrn( w, "ttr", inf.Ttr().Bytes(), Hashes::TTR::Size() );

			if( !inf.Ed2k().Empty() )
				AddUrn( w, "ed2k", inf.Ed2k().Bytes(), Hashes::ED2K::Size() );
			if( !inf.Md5().Empty() )
				AddUrn( w, "md5", inf.Md5().Bytes(), Hashes::MD5::Size() );

			w.Begin( g2::URL );
			w.Close( g2::URL );

			w.Begin( g2::SZ );
				w.Pod( inf.Size() );
			w.Close( g2::SZ );

			w.Begin( g2::DN );
				w.Write( inf.Name() );
			w.Close( g2::DN );

			w.Close( g2::H );
		}
				
		w.Pod( char(0) );
		w.Write( guid.Bytes(), 16 );
	w.Close( g2::QH2 );

	if( returnEndpoint.Empty() ) Send( qh, ep, ip::protocol::TCP );
	else Send( qh, returnEndpoint, ip::protocol::UDP );
/*
			case G2_PACKET_DN: dname = i->ReadString(); break;
			case G2_PACKET_SZR: {
				const int len = i->PayloadSize() == 8 ? 4 : 8;
				i->Read((byte*)&size_min, len);
				i->Read((byte*)&size_max, len, len);
			}
		//TODO only if we have it
		child_h->AddPacket(G2_PACKET_URL);
		
		child = child_h->AddPacket(G2_PACKET_SZ);
		child->Write64(hit.size);
		
		child = child_h->AddPacket(G2_PACKET_DN);
		child->WriteString(RelativeName(hit.name));
	}
	if(return_address.Empty()) p_sender->Send(qh);
	else net_manager.UdpSend(qh, return_address);
}
*/
}

void G2Net::Send(const g2::Packet& packet, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	if(proto == ip::protocol::UDP)
		pTransceiver_->Send(packet, endpoint);
	else if(hubs_.find(endpoint) != hubs_.end())
	{
		hubs_[endpoint]->Send(packet);
	}
}

void G2Net::ConnectMoreHubs()
{
	const uint needHubs = System::GetSettings()->net.maxHubs - hubs_.size();
	const uint amplifier = 5;
	uint needConnectors = needHubs * amplifier;
	needConnectors = needConnectors > connectors_.size() ? 
		needConnectors - connectors_.size() : 0;
	typedef std::vector<ip::Endpoint> EndpointsContainer;
	EndpointsContainer endpoints;

	System::GetHubCache()->Dump(std::back_inserter(endpoints), 
			boost::bind(&G2::HubInfo::endpoint, _1), 
			System::GetSettings()->net.maxHubs * amplifier);

	/*
	   //Testing
	endpoints.clear();
	ip::Endpoint test;
	test.FromString("192.168.1.4:6346");
	endpoints.push_back(test);
	*/

	needConnectors = std::min(needConnectors, uint(3));
	for(std::size_t i = 0; needConnectors && i < endpoints.size(); ++i)
	{
		const ip::Endpoint ep = endpoints[i];
		if(hubs_.find(ep) == hubs_.end() && 
				connectors_.find(ep) == connectors_.end())
		{
			System::LogBas() << "Connecting to node " << ep.ToString() << std::endl;
			G2NodePtr p(new G2Node(ep));
			connectors_[ep] = p;
			p->Connect();
			--needConnectors;
		}
	}
}

void G2Net::Detach(ip::Endpoint ep)
{
	System::LogAdv() << "Terminating connection " << ep.ToString() << std::endl;

	System::GetHubCache()->Remove(ep);

	if(hubs_.find(ep) != hubs_.end())
		System::GetSearchMgr()->HubDisconnected(ep);

	assert(hubs_.find(ep) != hubs_.end() || connectors_.find(ep) != connectors_.end());

	hubs_.erase(ep);
	connectors_.erase(ep);
	//io_.post(boost::bind(&G2Net::ActualDetach, this, endpoint));
}

void G2Net::OnHub(ip::Endpoint endpoint)
{
	System::LogBas() << "Connected to G2 hub " << endpoint.ToString() << std::endl;
	assert(hubs_.find(endpoint) == hubs_.end());
	assert(connectors_.find(endpoint) != connectors_.end());
	
	hubs_[endpoint] = connectors_[endpoint];
	connectors_.erase(endpoint);

	if(hubs_.size() >= System::GetSettings()->net.maxHubs)
	{
		for(AddressedNodes::iterator i = connectors_.begin(); 
				i != connectors_.end(); ++i)
			i->second->Close();
		connectors_.clear();
	}

	if(hubs_.size() == 1)
		CheckFirewall(endpoint);

	System::GetSearchMgr()->HubConnected(endpoint);
}

bool G2Net::Firewalled()
{
	if(endpoint_.Empty()) return true;

	return !(System::GetSettings()->net.directAble == Settings::YES || 
		(System::GetSettings()->net.directAble == Settings::AUTO && extcount_));
}

void G2Net::OnAccept(Gatekeeper::Ptr p, const bs::error_code& error)
{
	gatekeepers_.insert(p);
	p->Start();
	Gatekeeper::Ptr pGatekeeper = Gatekeeper::Ptr(new Gatekeeper);
	acceptor_.async_accept(pGatekeeper->Socket(), boost::bind(&G2Net::OnAccept, this, pGatekeeper, ba::placeholders::error));
}

void G2Net::OnMyIp(ip::Address addr)
{
	if(endpoint_.address != addr)
		System::LogBas() << "Resolved self IP: " << addr.ToString() << std::endl;
	endpoint_.address = addr;
}
