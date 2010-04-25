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

#include "g2node.hpp"
#include "verbose.hpp"
#include "misc.hpp"
#include "g2net.hpp"
#include "identity.hpp"
#include <boost/algorithm/string.hpp>
#include "g2packet.hpp"
#include "debug.hpp"
#include <stdexcept>
#include "identity.hpp"
#include "staticname.hpp"
#include <iostream>
#include "packetheader.hpp"
#include "time.hpp"
#include <assert.h>
#include "application.hpp"
#include "hubcache.hpp"
#include <boost/bind.hpp>

extern Verbose verb;

const std::time_t LNI_EXPIRE = 120;
const std::time_t CONNECT_EXPIRE = 5;

G2Node::G2Node(Application& app, Net::Endpoint e):
	app_(app),
	socket_(app_.io), 
	g2mode_(false),
	response_(BUFFER_SIZE),
	lniTime_(0),
	periodLNI_(Time::Minutes(1))
{
	myInfo_.endpoint = e;
	verb.dev << "Connecting to " << e.ToString() << verb.flush;
	ba::ip::address_v4 ip(e.ip.value);
	ba::ip::tcp::endpoint asioEndpoint(ba::ip::address_v4(e.ip.Reversed()), e.port);
	socket_.async_connect(asioEndpoint, boost::bind(&G2Node::OnConnected, this, ba::placeholders::error));
	status_ = CONNECT;
	startTime_ = Time::Now();
}
	
void G2Node::OnConnected(const bs::error_code& err)
{
	if(!err)
	{
		verb.dev << "Connected to " << myInfo_.endpoint.ToString() << verb.flush;
		std::ostream r(&request_);
		r << "GNUTELLA CONNECT/0.6\r\n";
		Net::Endpoint myaddr = app_.pNet->SelfInfo().endpoint;
		if(!myaddr.ip.Empty())
			r << "Listen-IP: " << app_.pNet->SelfInfo().endpoint.ToString() << "\r\n";
		r << "Remote-IP: " << myInfo_.endpoint.ip.ToString() << "\r\n";
		r << "User-Agent: " << Ident::fullname << "\r\n";
		r << "Accept: application/x-gnutella2\r\n";
		r << "X-Hub: False\r\n";
		r << "X-Hub-Needed: True\r\n";
		r << "\r\n";
		ba::async_write(socket_, request_, boost::bind(&G2Node::OnGreetingSent, this, ba::placeholders::error));
		status_ = HANDSHAKE;
	}
	else if(err != ba::error::operation_aborted) 
	{
		verb.dev << "Failed to connect to " << myInfo_.endpoint.ToString() << " " << err.message() << verb.flush;
		DetachMe();
	}
}

void G2Node::OnGreetingSent(const bs::error_code& err)
{
	if(!err)
		ba::async_read_until(socket_, response_, "\r\n\r\n", boost::bind(&G2Node::OnGreetingResponse, this, ba::placeholders::error));
	else if(err != ba::error::operation_aborted) 
	{
		verb.dev << "OnGreetingSent " << myInfo_.endpoint.ToString() << " " << err.message() << verb.flush;
		DetachMe();
	}
}

void G2Node::Send(const G2::Packet& packet)
{
	dispatchQueue_.push(packet);
	if(packetBuf_.empty())
		SendPackets();
}

void G2Node::SendPackets()
{
	assert(packetBuf_.empty());
	dispatchQueue_.front().Pack(packetBuf_);
	ba::async_write(socket_, ba::buffer(packetBuf_), boost::bind(&G2Node::OnPacketSent, this, ba::placeholders::error));
}

void G2Node::OnPacketSent(const bs::error_code& err)
{
	if(!err)
	{
		packetBuf_.clear();
		dispatchQueue_.pop();
		if(!dispatchQueue_.empty())
			SendPackets();
	}
	else if(err != ba::error::operation_aborted) 
	{
		verb.dev << "OnPacketSent " << myInfo_.endpoint.ToString() << " " << err.message() << verb.flush;
		DetachMe();
	}
}

void G2Node::OnGreetingResponse(const bs::error_code& err)
{
	if(!err)
	{
		std::istream responseStream(&response_);
		std::string line;
		uint code;
		if(responseStream >> line >> code )
		{
			while(std::getline(responseStream, line))
			{
				std::stringstream s(line);
				std::string header;
				s >> header;
				if(boost::iequals(header, "Remote-IP:"))
				{
					std::string strIp;
					s >> strIp;
					Net::IpAddress ip;
					if(ip.FromString(strIp))
						app_.pNet->OnMyIp(ip);
				}
				else if(boost::iequals(header, "X-Try-Hubs:"))
				{
					std::getline(s, line);
					ExtractHubs(line);
				}
			}

			if(code == 200)
			{
				std::ostream r(&request_);
				r << "GNUTELLA/0.6 200 OK\r\n";
				r << "Content-Type: application/x-gnutella2\r\n";
				r << "X-Hub: False\r\n";
				r << "\r\n";
				ba::async_write(socket_, request_, boost::bind(&G2Node::OnG2Connected, this, ba::placeholders::error));
			}
			else DetachMe();
		}
		else DetachMe();
	}
	else if(err != ba::error::operation_aborted) 
	{
		verb.dev << "OnGreetingResponse " << myInfo_.endpoint.ToString() << " " << err.message() << verb.flush;
		DetachMe();
	}
}

void G2Node::ExtractHubs(const std::string& strHubs)
{
	std::vector<std::string> hubs;
	boost::split(hubs, strHubs, boost::is_any_of(","));
	for(std::size_t i = 0; i < hubs.size(); ++i)
	{
		std::stringstream s(hubs[i]);
		std::string sHub;
		s >> sHub;
		Net::Endpoint ep;
		if(ep.FromString(sHub))
			app_.pHubCache->Add(ep, time(0)); //TODO fix timespamping
	}
}

void G2Node::OnG2Connected(const bs::error_code& err)
{
	if(!err)
	{
		status_ = G2;
		g2mode_ = true;
		lniTime_ = std::time(0);
		verb.adv << "Connected to G2 hub: " << myInfo_.endpoint.ToString() << verb.flush;
		app_.pNet->OnHub(myInfo_.endpoint);
		ReadPacket();
	}
	else if(err != ba::error::operation_aborted) 
	{
		verb.dev << "OnG2Connected " << myInfo_.endpoint.ToString() << " " << err.message() << verb.flush;
		DetachMe();
	}
}

void G2Node::ReadPacket()
{
	g2buffer_.resize(1);
	rawPacket_.clear();
	ba::async_read(socket_, ba::buffer(g2buffer_), ba::transfer_all(), boost::bind(&G2Node::OnControlByte, this, ba::placeholders::error));
}

G2Node::~G2Node()
{
	//TRACE("DESTROYING");
}

void G2Node::OnControlByte(const bs::error_code& err)
{
	assert(g2buffer_.size() == 1);
	if(!err)
	{
		rawPacket_.push_back(g2buffer_[0]);
		G2::ControlByte cb(g2buffer_[0]);
		g2buffer_.resize(cb.lengthSize + cb.nameSize);
		ba::async_read(socket_, ba::buffer(g2buffer_), ba::transfer_all(), boost::bind(&G2Node::OnPacketHeader, this, ba::placeholders::error));
	}
	else if(err != ba::error::operation_aborted) 
	{
		verb.dev << "OnControlByte " << myInfo_.endpoint.ToString() << " " << err.message() << verb.flush;
		DetachMe();
	}
}

void G2Node::OnPacketHeader(const bs::error_code& err)
{
	if(!err)
	{
		assert(g2buffer_.size() > 0);
		rawPacket_.insert(rawPacket_.end(), g2buffer_.begin(), g2buffer_.end());
		G2::PacketHeader hd;
		if(hd.Decode(&rawPacket_[0], rawPacket_.size()))
		{
			if(hd.dataSize > 0)
			{
				g2buffer_.resize(hd.dataSize);
				ba::async_read(socket_, ba::buffer(g2buffer_), ba::transfer_all(), boost::bind(&G2Node::OnPayload, this, ba::placeholders::error));
			}
			else
				HandlePacket();
		}
		else
			ReadPacket();
	}
	else if(err != ba::error::operation_aborted) 
	{
		verb.dev << "OnPacketHeader " << myInfo_.endpoint.ToString() << " " << err.message() << verb.flush;
		DetachMe();
	}
}

void G2Node::OnPayload(const bs::error_code& err)
{
	if(!err)
	{
		rawPacket_.insert(rawPacket_.end(), g2buffer_.begin(), g2buffer_.end());
		HandlePacket();
	}
	else if(err != ba::error::operation_aborted) 
	{
		verb.dev << "OnPayload " << myInfo_.endpoint.ToString() << " " << err.message() << verb.flush;
		DetachMe();
	}
}

void G2Node::HandlePacket()
{
	G2::Packet pk;
	try
	{
		pk.Assign(rawPacket_);
		//std::vector<byte> test;
		//pk.Pack(test);
		if(pk.type == G2::PacketType::LNI)
		{
			for(G2::PacketsContainer::iterator i = pk.packets.begin(); i != pk.packets.end(); i++) 
			{
				switch(i->type) 
				{
					case G2::PacketType::GU:
						i->payload.read(myInfo_.guid.bytes, 16);
						break;
						//TODO other packets
				}
			}
			lniTime_ = std::time(0);
		}
		else
			app_.pNet->OnPacket(pk, myInfo_.endpoint, Net::Protocol::TCP);
	}
	catch(G2::Packet::Error& e)
	{
		verb.adv << "Host " << myInfo_.endpoint.ToString() << " sent a corrupted packet: " << e.what() << verb.flush;
	}
	catch(G2::Payload::Error& e)
	{
		verb.adv << "Host " << myInfo_.endpoint.ToString() << " sent a corrupted packet: " << e.what() << verb.flush;
	}

	ReadPacket();
}

void G2Node::UpdateLNI()
{
	NodeInfo self = app_.pNet->SelfInfo();
	G2::Packet lni(G2::PacketType::LNI);

	G2::PacketsContainer::iterator i = lni.packets.add(G2::PacketType::NA);
	i->payload.write_pod<uint32>(self.endpoint.ip.value);
	i->payload.write_pod<uint16>(self.endpoint.port);

	lni.packets.add(G2::Packet(G2::PacketType::GU, self.guid.bytes, 16));

	lni.packets.add(G2::Packet(G2::PacketType::V, (char*)&Ident::vid, 4));

	Send(lni);
}

void G2Node::OnTimer()
{
	if(g2mode_)
	{
		if(Time::Since(lniTime_) > LNI_EXPIRE)
		{
	       		verb.adv << "Host " << myInfo_.endpoint.ip.ToString() << " doesn't update LNI. Dropping." << verb.flush;
	       		DetachMe();
		}
		else if(periodLNI_.Set())
			UpdateLNI();
	}
	else if(Time::Since(startTime_) > CONNECT_EXPIRE)
		DetachMe();
}

NodeInfo G2Node::Info()
{
	return myInfo_;
}

void G2Node::Close()
{
	g2mode_ = false;
	status_ = CLOSE;
	socket_.close();
}
	
void G2Node::DetachMe()
{
	g2mode_ = false;
	status_ = CLOSE;
	socket_.close();
	//io_.post(boost::bind(&G2Net::Detach, &net_, myInfo_.endpoint));
	app_.pNet->Detach(myInfo_.endpoint);
}
