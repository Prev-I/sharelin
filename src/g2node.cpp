/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov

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

extern Verbose verb;

const std::time_t LNI_EXPIRE = 120;

G2Node::G2Node(ba::io_service& io, G2Net& net, EndpointV4 e):
	io_(io),
	socket_(io), 
	timer_(io, boost::posix_time::seconds(5)), 
	net_(net), 
	g2mode_(false),
	response_(BUFFER_SIZE),
	lniTime_(0)
{
	myInfo_.endpoint = e;
	verb.dev << "Connecting to " << EndpointToString(e) << verb.flush;
	ba::ip::address_v4 ip(e.ip);
	ba::ip::tcp::endpoint asioEndpoint(ba::ip::address_v4(e.ip), e.port);
	socket_.async_connect(asioEndpoint, boost::bind(&G2Node::OnConnected, this, ba::placeholders::error));
	timer_.async_wait(boost::bind(&G2Node::OnTimer, this, ba::placeholders::error));
	periodLNI_.SetMinutes(1, Period::DONT_WAIT);
}
	
void G2Node::OnConnected(const bs::error_code& err)
{
	if(!err)
	{
		verb.dev << "Connected to " << EndpointToString(myInfo_.endpoint) << verb.flush;
		std::ostream r(&request_);
		r << "GNUTELLA CONNECT/0.6\r\n";
		EndpointV4 myaddr = net_.SelfInfo().endpoint;
		if(myaddr.ip != INVALID_IP)
			r << "Listen-IP: " << EndpointToString(net_.SelfInfo().endpoint) << "\r\n";
		r << "Remote-IP: " << IpToString(myInfo_.endpoint.ip) << "\r\n";
		r << "User-Agent: " << MY_FULL_NAME << "\r\n";
		r << "Accept: application/x-gnutella2\r\n";
		r << "X-Hub: False\r\n";
		r << "X-Hub-Needed: True\r\n";
		r << "\r\n";
		ba::async_write(socket_, request_, boost::bind(&G2Node::OnGreetingSent, this, ba::placeholders::error));
	}
	else 
	{
		verb.dev << "Failed to connect to " << EndpointToString(myInfo_.endpoint) << " " << err.message() << verb.flush;
		DetachMe();
	}
}

void G2Node::OnGreetingSent(const bs::error_code& err)
{
	if(!err)
		ba::async_read_until(socket_, response_, "\r\n\r\n", boost::bind(&G2Node::OnGreetingResponse, this, ba::placeholders::error));
	else
	{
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
	std::cout << "Dispatching " << StaticName::ToString(dispatchQueue_.front().type) << std::endl;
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
	else
		DetachMe();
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
					IPv4 ip = StringToIp(strIp);
					net_.OnMyIp(ip);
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
				return;
			}
		}
	}

	DetachMe();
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
		EndpointV4 ep;
		ep = StringToEndpoint(sHub);
		if(!ep.Empty())
			net_.hubCache.Add(ep, time(0)); //TODO fix timespamping
	}
}

void G2Node::OnG2Connected(const bs::error_code& err)
{
	if(!err)
	{
		g2mode_ = true;
		lniTime_ = std::time(0);
		verb.adv << "Connected to G2 hub: " << EndpointToString(myInfo_.endpoint) << verb.flush;
		ReadPacket();
	}
	else
		DetachMe();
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
		ASSERT(g2buffer_.size() == 1);
	if(!err)
	{
		rawPacket_.push_back(g2buffer_[0]);
		G2::ControlByte cb(g2buffer_[0]);
		std::cout << "GOT CB. " << cb.lengthSize << " " << cb.nameSize << std::endl;
		g2buffer_.resize(cb.lengthSize + cb.nameSize);
		ba::async_read(socket_, ba::buffer(g2buffer_), ba::transfer_all(), boost::bind(&G2Node::OnPacketHeader, this, ba::placeholders::error));
	}
	else
	{
		std::cout << "CB! " << err.message() << std::endl;
		DetachMe();
	}
}

void G2Node::OnPacketHeader(const bs::error_code& err)
{
	if(!err)
	{
		ASSERT(g2buffer_.size() > 0);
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
	else
	{
		std::cout << "PH!" << std::endl;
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
	else
	{
		std::cout << "PL!" << std::endl;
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
			net_.OnPacket(pk, myInfo_.endpoint);
	}
	catch(G2::Packet::Error& e)
	{
		verb.adv << "Host " << EndpointToString(myInfo_.endpoint) << " sent a corrupted packet: " << e.what() << verb.flush;
	}
	catch(G2::Payload::Error& e)
	{
		verb.adv << "Host " << EndpointToString(myInfo_.endpoint) << " sent a corrupted packet: " << e.what() << verb.flush;
	}

	ReadPacket();
}

void G2Node::UpdateLNI()
{
	NodeInfo self = net_.SelfInfo();
	G2::Packet lni(G2::PacketType::LNI);

	G2::PacketsContainer::iterator i = lni.packets.add(G2::PacketType::NA);
	i->payload.write_pod<uint32>(self.endpoint.ip);
	i->payload.write_pod<uint16>(self.endpoint.port);

	lni.packets.add(G2::Packet(G2::PacketType::GU, self.guid.bytes, 16));

	lni.packets.add(G2::Packet(G2::PacketType::V, (char*)&MY_VENDOR_ID, 4));

	Send(lni);
}

void G2Node::OnTimer(const bs::error_code& err)
{
	if(!err)
	{
		if(g2mode_ && Since(lniTime_) > LNI_EXPIRE)
		{
		       verb.adv << "Host " << EndpointToString(myInfo_.endpoint) << " doesn't update LNI. Dropping." << verb.flush;
		       Close();
		}
		else if(!g2mode_)
			Close();
		else
		{
			ASSERT(g2mode_);

			if(periodLNI_.Set())
				UpdateLNI();

			timer_.expires_from_now(boost::posix_time::seconds(1));
			timer_.async_wait(boost::bind(&G2Node::OnTimer, this, ba::placeholders::error));
		}
	}
}

NodeInfo G2Node::Info()
{
	return myInfo_;
}

void G2Node::Close()
{
	g2mode_ = false;
	bs::error_code err;
	socket_.cancel(err);
}
	
void G2Node::DetachMe()
{

	socket_.close();
	bs::error_code err;
	timer_.cancel(err);
	io_.post(boost::bind(&G2Net::Detach, &net_, myInfo_.endpoint));
}
