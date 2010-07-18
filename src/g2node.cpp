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

#include "g2node.hpp"
#include "g2net.hpp"
#include "identity.hpp"
#include <boost/algorithm/string.hpp>
#include "g2packet.hpp"
#include <stdexcept>
#include "identity.hpp"
#include "staticname.hpp"
#include <iostream>
#include <assert.h>
#include "system.hpp"
#include "hubcache.hpp"
#include <boost/bind.hpp>
#include "sharemanager.hpp"
#include "queryhashtable.hpp"
#include "zlib.hpp"

G2Node::G2Node(ip::Endpoint e):
	socket_(System::GetIo()), 
	g2mode_(false),
	response_(BUFFER_SIZE),
	lniTime_(0),
	periodLNI_(Time::Minutes(1)),
	periodQHT_(Time::Minutes(5)),
	qhtTime_(0)
{
	myInfo_.endpoint = e;
}
	
void G2Node::Connect()
{
	const ip::Endpoint e = myInfo_.endpoint;
	System::LogAdv() << "Connecting to " << e.ToString() << std::endl;
	ba::ip::address_v4 ip(e.address.value);
	ba::ip::tcp::endpoint asioEndpoint(ba::ip::address_v4(e.address.Reversed()), e.port);
	socket_.async_connect(asioEndpoint, boost::bind(&G2Node::OnConnected, shared_from_this(), ba::placeholders::error));
	status_ = CONNECT;
	startTime_ = System::Now();
}

void G2Node::OnConnected(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err)
	{
		System::LogAdv() << "Connected to " << myInfo_.endpoint.ToString() << std::endl;
		std::ostream r(&request_);
		r << "GNUTELLA CONNECT/0.6\r\n";
		ip::Endpoint myaddr = System::GetEndpoint();
		if(!myaddr.address.Empty())
			r << "Listen-IP: " << System::GetEndpoint() << "\r\n";
		r << "Remote-IP: " << myInfo_.endpoint.address.ToString() << "\r\n";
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
		System::LogAdv() << "Failed to connect to " << myInfo_.endpoint.ToString() << " " << err.message() << std::endl;
		DetachMe();
	}
}

void G2Node::OnGreetingSent(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err)
		ba::async_read_until(socket_, response_, "\r\n\r\n", boost::bind(&G2Node::OnGreetingResponse, shared_from_this(), ba::placeholders::error));
	else if(err != ba::error::operation_aborted) 
	{
		System::LogDev() << "OnGreetingSent " << myInfo_.endpoint.ToString() << " " << err.message() << std::endl;
		DetachMe();
	}
}

void G2Node::Send(const g2::Packet& packet)
{
	dispatchQueue_.push(packet);
	if(packetBuf_.empty())
		SendPackets();
}

void G2Node::SendPackets()
{
	assert(packetBuf_.empty());
	g2::Packet& pk = dispatchQueue_.front();
	g2::Reader r(pk);
//	std::cout << "Sending " << StaticName::ToString(r.Type()) << std::endl;
	packetBuf_.resize(pk.Size());
	std::memcpy(&packetBuf_[0], pk.Bytes(), pk.Size());
	ba::async_write(socket_, ba::buffer(packetBuf_), boost::bind(&G2Node::OnPacketSent, shared_from_this(), ba::placeholders::error));
}

void G2Node::OnPacketSent(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err)
	{
		packetBuf_.clear();
		dispatchQueue_.pop();
		if(!dispatchQueue_.empty())
			SendPackets();
	}
	else if(err != ba::error::operation_aborted) 
	{
		System::LogDev() << "OnPacketSent " << myInfo_.endpoint.ToString() << " " << err.message() << std::endl;
		DetachMe();
	}
}

void G2Node::OnGreetingResponse(const bs::error_code& err)
{
	if(status_ == CLOSED) return;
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
					ip::Address addr;
					if(addr.FromString(strIp))
						System::GetNetwork()->OnMyIp(addr);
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
				ba::async_write(socket_, request_, boost::bind(&G2Node::OnG2Connected, shared_from_this(), ba::placeholders::error));
			}
			else 
			{
				Close();
				DetachMe();
			}
		}
		else 
		{
			Close();
			DetachMe();
		}
	}
	else if(err != ba::error::operation_aborted) 
	{
		System::LogDev() << "OnGreetingResponse " << myInfo_.endpoint.ToString() << " " << err.message() << std::endl;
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
		ip::Endpoint ep;
		if(ep.FromString(sHub))
			System::GetHubCache()->Touch(ep, System::Now()); //TODO fix timespamping
	}
}

void G2Node::OnG2Connected(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err)
	{
		status_ = G2;
		g2mode_ = true;
		lniTime_ = std::time(0);
		System::LogAdv() << "Connected to G2 hub: " << myInfo_.endpoint.ToString() << std::endl;
		System::GetNetwork()->OnHub(myInfo_.endpoint);
		UpdateQHT();
		ReadPacket();
	}
	else if(err != ba::error::operation_aborted) 
	{
		System::LogDev() << "OnG2Connected " << myInfo_.endpoint.ToString() << " " << err.message() << std::endl;
		DetachMe();
	}
}

void G2Node::ReadPacket()
{
	g2buffer_.resize(1);
	rawPacket_.clear();
	ba::async_read(socket_, ba::buffer(g2buffer_), ba::transfer_all(), boost::bind(&G2Node::OnControlByte, shared_from_this(), ba::placeholders::error));
}

G2Node::~G2Node()
{
	//TRACE("DESTROYING");
}

void G2Node::OnControlByte(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	assert(g2buffer_.size() == 1);
	if(!err)
	{
		rawPacket_.push_back(g2buffer_[0]);
		g2::ControlByte cb(g2buffer_[0]);
		g2buffer_.resize(cb.lengthSize + cb.nameSize);
		ba::async_read(socket_, ba::buffer(g2buffer_), ba::transfer_all(), boost::bind(&G2Node::OnPacketHeader, shared_from_this(), ba::placeholders::error));
	}
	else if(err != ba::error::operation_aborted) 
	{
		System::LogDev() << "OnControlByte " << myInfo_.endpoint.ToString() << " " << err.message() << std::endl;
		DetachMe();
	}
}

void G2Node::OnPacketHeader(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err)
	{
		assert(g2buffer_.size() > 0);
		rawPacket_.insert(rawPacket_.end(), g2buffer_.begin(), g2buffer_.end());
		g2::Header hd;
		try{ hd.Decode(&rawPacket_[0], rawPacket_.size()); }
		catch( std::exception& e)
		{
			ReadPacket();
			return;
		}

		if(hd.dataSize > 0)
		{
			g2buffer_.resize(hd.dataSize);
			ba::async_read(socket_, ba::buffer(g2buffer_), ba::transfer_all(), boost::bind(&G2Node::OnPayload, shared_from_this(), ba::placeholders::error));
		}
		else HandlePacket();
	}
	else if(err != ba::error::operation_aborted) 
	{
		System::LogDev() << "OnPacketHeader " << myInfo_.endpoint.ToString() << " " << err.message() << std::endl;
		DetachMe();
	}
}

void G2Node::OnPayload(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err)
	{
		rawPacket_.insert(rawPacket_.end(), g2buffer_.begin(), g2buffer_.end());
		HandlePacket();
	}
	else if(err != ba::error::operation_aborted) 
	{
		System::LogDev() << "OnPayload " << myInfo_.endpoint.ToString() << " " << err.message() << std::endl;
		DetachMe();
	}
}

void G2Node::HandlePacket()
{
//	try
	{
		g2::Packet pk;
		pk.GetBuffer()->assign(&rawPacket_[0], rawPacket_.size());
		//std::vector<byte> test;
		//pk.Pack(test);

		g2::Reader r(pk);
		if(r.Type() == g2::LNI)
		{
			while(r.Next())
			{
				switch(r.Type())
				{
					case g2::GU:
						r.Read(myInfo_.guid.Bytes(), 16);
						break;
				}
			}

			lniTime_ = std::time(0);
		}

		System::GetNetwork()->OnPacket(pk, myInfo_.endpoint, ip::protocol::TCP);
		/*
		if(pk.type == G2::PacketType::LNI)
		{
			for(G2::PacketsContainer::iterator i = pk.packets.begin(); i != pk.packets.end(); i++) 
			{
				switch(i->type) 
				{
					case G2::PacketType::GU:
						i->payload.read(myInfo_.guid.Bytes(), 16);
						break;
						//TODO other packets
				}
			}
		}
		else
			*/
	}
//	catch(std::exception& e)
	{
//		System::LogBas() << "Host " << myInfo_.endpoint.ToString() << " sent a corrupted packet: " << e.what() << std::endl;
	}

	ReadPacket();
}

void G2Node::UpdateLNI()
{
	g2::Packet lni;
	g2::Writer w(lni);

	w.Begin(g2::LNI);

	w.Begin(g2::NA);
	ip::Endpoint self = System::GetEndpoint();
	w.Pod(self.address.value);
	w.Pod(self.port);
	w.Close(g2::NA);

	w.Begin(g2::GU);
	w.Write(System::Guid().Get(), 16);
	w.Close(g2::GU);

	w.Begin(g2::V);
	w.Pod(Ident::vid);
	w.Close(g2::V);

	w.Close(g2::LNI);

/*
	G2::PacketsContainer::iterator i = lni.packets.add(G2::PacketType::NA);
	i->payload.write_pod<uint32>(self.endpoint.address.value);
	i->payload.write_pod<uint16>(self.endpoint.port);

	lni.packets.add(G2::Packet(G2::PacketType::GU, self.guid.Get(), 16));

	lni.packets.add(G2::Packet(G2::PacketType::V, (char*)&Ident::vid, 4));
*/
	Send(lni);
}

void G2Node::ResetQHT()
{
	const share::QueryHashTable& qht = System::GetShareMgr()->Qht();

	g2::Packet pk;
	g2::Writer w(pk);

	w.Begin(g2::QHT);
	w.Pod(char(0));
	w.Pod(qht.SizeInBits());
	w.Pod(char(1));
	w.Close(g2::QHT);
	Send(pk);
}

void G2Node::SendQHT()
{
	const share::QueryHashTable& qht = System::GetShareMgr()->Qht();
	const uint packetSize = 1024;
	std::vector<char> inverted( qht.Size() );
	uint count = 0;
	for(uint i = 0; i < qht.Size(); ++i)
	{
		if(*(qht.Bytes() + i))
			++count;
		inverted.at(i) = 0xFF - *(qht.Bytes() + i);
	}
	//std::cout << count << "/" << qht.Size() << std::endl;

	std::vector<char> compressed( ZLib::CompressBound( qht.Size() ) );
	uint compressedSize;
	try { compressedSize = ZLib::Compress( &inverted[0], qht.Size(), &compressed[0], compressed.size() ); }
	catch (std::exception& err)
	{
		System::LogBas() << "QHT compression error: " << err.what() << std::endl;
		return;
	}
	//std::cout << "QHT SIZE: " << qht.Size() << " COMPRESSED: " << compressedSize << std::endl;

	uint8 total = compressedSize / packetSize + (compressedSize % packetSize ? 1 : 0);

	assert(compressedSize / packetSize + 1 < 256);

	uint offset = 0;

	for( uint8 i = 0; i < total; ++i)
	{
		g2::Packet pk;
		g2::Writer w(pk);

		w.Begin(g2::QHT);
		w.Pod(char(1)); //command
		w.Pod(char(i + 1)); //fragment number
		w.Pod(char(total));
		w.Pod(char(1)); //compressed
		w.Pod(char(1)); //g2

		const uint len = std::min(packetSize, compressedSize - offset);
		w.Write( &compressed[offset], len );
		offset += len;

		w.Close(g2::QHT);
		Send(pk);
	}
}

void G2Node::UpdateQHT()
{
	//std::cout << "Updating QHT on " << myInfo_.endpoint << std::endl;
	//std::cout << qhtTime_ << " " << app_.pShareMan->QhtTime() << std::endl;
	if(qhtTime_ == System::GetShareMgr()->QhtTime()) return;
	qhtTime_ = std::time(0);

	ResetQHT();
	SendQHT();

}


void G2Node::OnTimer()
{
	if(g2mode_)
	{
		if(System::Since(lniTime_) > LNI_EXPIRE)
		{
	       		System::LogAdv() << "Host " << myInfo_.endpoint.address.ToString() << " doesn't update LNI. Dropping." << std::endl;
			Close();
	       		DetachMe();
		}
		else if(periodLNI_.Set())
			UpdateLNI();
		else if(periodQHT_.Set())
			UpdateQHT();
	}
	else if(System::Since(startTime_) > CONNECT_EXPIRE)
	{
		Close();
		DetachMe();
	}
}

G2::NodeInfo G2Node::Info()
{
	return myInfo_;
}

void G2Node::Close()
{
	g2mode_ = false;
	status_ = CLOSED;
	socket_.close();
}
	
void G2Node::DetachMe()
{
	boost::shared_ptr< G2Node > me = shared_from_this();
	g2mode_ = false;
	status_ = CLOSED;
	//socket_.close();
	//io_.post(boost::bind(&G2Net::Detach, &net_, myInfo_.endpoint));
	System::GetNetwork()->Detach(myInfo_.endpoint);
}
