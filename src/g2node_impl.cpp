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

#include <stdexcept>
#include <cassert>

#include <boost/algorithm/string.hpp>
#include <boost/bind.hpp>

#include "g2node_impl.hpp"
#include "g2net.hpp"
#include "appdefs.hpp"
#include "g2packet.hpp"
#include "staticname.hpp"
#include "app.hpp"
#include "hubcache.hpp"
#include "share.hpp"
#include "queryhashtable.hpp"
#include "zlib.hpp"
#include "log.hpp"

namespace {
	const std::time_t ALIVE_TIMEOUT = 20;
}

G2NodeImpl::G2NodeImpl(G2Connector::Ptr pConnector):
	pSocket_(pConnector->releaseSocket()),
	timestamp_(0),
	periodLNI_(boost::posix_time::minutes(1)),
	periodPing_(boost::posix_time::seconds(15)),
	periodQHT_(boost::posix_time::minutes(5)),
	qhtTime_(0),
	closed_(false),
	sender_(*pSocket_),
	receiver_(*pSocket_)
{
	myInfo_.endpoint = pConnector->endpoint();
	myInfo_.agent = pConnector->agent();
}
	
void G2NodeImpl::Send(const G2::Packet& packet)
{
	if(sender_.active()) 
		dispatchQueue_.push(packet);
	else 
		sender_.send(packet, boost::bind(&G2NodeImpl::onSent, shared_from_this(), ba::placeholders::error));
}

void G2NodeImpl::onPacket(const G2::Packet& pk, const bs::error_code& err)
{
	if(closed_) return;

	if(!err)
	{
		try 
		{ 
			HandlePacket(pk);
		}
		catch(std::exception& e)
		{
			logger::adv << "Host " << myInfo_.endpoint << " sent a corrupted packet: " << e.what() << std::endl;
			stats_.badPackets++;
		}

		receiver_.receive(boost::bind(&G2NodeImpl::onPacket, shared_from_this(), _1, _2));
	}
	else if(err != ba::error::operation_aborted) 
	{
		logger::dev << "G2NodeImpl::onPacket " << myInfo_.endpoint << " " << err.message() << std::endl;
		DetachMe();
	}
}

void G2NodeImpl::onSent(const bs::error_code& err)
{
	if(closed_) return;

	if(!err)
	{
		stats_.sentPackets++;
		if(!dispatchQueue_.empty())
		{
			sender_.send(dispatchQueue_.front(), boost::bind(&G2NodeImpl::onSent, shared_from_this(), ba::placeholders::error));
			dispatchQueue_.pop();
		}
	}
	else if(err != ba::error::operation_aborted) 
	{
		logger::dev << "G2NodeImpl::onSent " << myInfo_.endpoint << " " << err.message() << std::endl;
		DetachMe();
	}
}

void G2NodeImpl::Ping()
{
	//logger::dev << "Pinging neighboring hub " << myInfo_.endpoint << std::endl;

	G2::Packet pi;
	G2::Writer w(pi);
	w.Begin(G2::PI);
	w.Close(G2::PI);

	Send(pi);
}

void G2NodeImpl::Start()
{
	timestamp_ = app::now();
	stats_.startTime = app::now();
	UpdateQHT();
	receiver_.receive(boost::bind(&G2NodeImpl::onPacket, shared_from_this(), _1, _2));
}

void G2NodeImpl::HandlePacket(const G2::Packet& pk)
{
	G2::Reader r(pk);
	if(r.Type() == G2::LNI)
	{
		while(r.Next())
		{
			switch(r.Type())
			{
				case G2::GU:
					r.Child().Read(myInfo_.guid.bytes(), 16);
					break;
			}
		}

	}

	app::g2net()->OnPacket(pk, myInfo_.endpoint, ip::protocol::TCP);

	stats_.goodPackets++;
	timestamp_ = app::now();
}

void G2NodeImpl::UpdateLNI()
{
	G2::Packet lni;
	G2::Writer w(lni);

	w.Begin(G2::LNI);

	w.Begin(G2::NA);
	const ip::Endpoint self = app::endpoint();
	w.Pod(self.address.value);
	w.Pod(self.port);
	w.Close(G2::NA);

	w.Begin(G2::GU);
	w.Write(app::guid().get(), 16);
	w.Close(G2::GU);

	w.Begin(G2::V);
	w.Pod(app::vid);
	w.Close(G2::V);

	w.Close(G2::LNI);

	Send(lni);
}

void G2NodeImpl::ResetQHT()
{
	const QueryHashTable& qht = app::getShare()->qht();

	G2::Packet pk;
	G2::Writer w(pk);

	w.Begin(G2::QHT);
	w.Pod(char(0));
	w.Pod(qht.SizeInBits());
	w.Pod(char(1));
	w.Close(G2::QHT);
	Send(pk);
}

void G2NodeImpl::SendQHT()
{
	const QueryHashTable& qht = app::getShare()->qht();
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

	std::vector<char> compressed( ZLib::compressBound( qht.Size() ) );
	uint compressedSize;
	try { compressedSize = ZLib::compress( &inverted[0], qht.Size(), &compressed[0], compressed.size() ); }
	catch (std::exception& err)
	{
		logger::bas << "QHT compression error: " << err.what() << std::endl;
		return;
	}
	//std::cout << "QHT SIZE: " << qht.Size() << " COMPRESSED: " << compressedSize << std::endl;

	uint8 total = compressedSize / packetSize + (compressedSize % packetSize ? 1 : 0);

	assert(compressedSize / packetSize + 1 < 256);

	uint offset = 0;

	for( uint8 i = 0; i < total; ++i)
	{
		G2::Packet pk;
		G2::Writer w(pk);

		w.Begin(G2::QHT);
		w.Pod(char(1)); //command
		w.Pod(char(i + 1)); //fragment number
		w.Pod(char(total));
		w.Pod(char(1)); //compressed
		w.Pod(char(1)); //g2

		const uint len = std::min(packetSize, compressedSize - offset);
		w.Write( &compressed[offset], len );
		offset += len;

		w.Close(G2::QHT);
		Send(pk);
	}
}

void G2NodeImpl::UpdateQHT()
{
	//std::cout << "Updating QHT on " << myInfo_.endpoint << std::endl;
	//std::cout << qhtTime_ << " " << app_.pShareMan->QhtTime() << std::endl;
	if(qhtTime_ == app::getShare()->qhtTime()) return;
	qhtTime_ = std::time(0);

	ResetQHT();
	SendQHT();

}


void G2NodeImpl::OnTimer()
{
	if(app::since(timestamp_) > ALIVE_TIMEOUT)
	{
		logger::bas << "Hub " << myInfo_.endpoint << " timeout. Disconnecting." << std::endl;
		Close();
		DetachMe();
		return;
	}

	if(periodLNI_.set()) UpdateLNI();

	if(periodQHT_.set()) UpdateQHT();

	if(periodPing_.set()) Ping();
}

void G2NodeImpl::Close()
{
	if(!closed_)
	{
		closed_ = true;
		if(pSocket_->is_open()) pSocket_->close();
	}
}
	
void G2NodeImpl::DetachMe()
{
	Close();
	boost::shared_ptr< G2Node > me = shared_from_this();
	app::g2net()->Detach(me);
}
