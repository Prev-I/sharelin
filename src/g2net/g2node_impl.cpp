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

#include "foreach.hpp"
#include "staticname.hpp"

#include "../appdefs.hpp"
#include "../g2tools.hpp"
#include "../g2packet.hpp"
#include "../app.hpp"
#include "../share.hpp"
#include "../verb.hpp"

#include "neighbors.hpp"
#include "g2node_impl.hpp"

namespace {
	const std::time_t ALIVE_TIMEOUT = 20;
}

G2NodeImpl::G2NodeImpl(g2::Connector::Ptr pConnector, g2::Neighbors& neighbors):
	pSock_(pConnector->releaseSocket()),
	neighbors_(neighbors),
	timestamp_(0),
	periodLNI_(boost::posix_time::minutes(1)),
	periodPing_(boost::posix_time::seconds(15)),
	periodQHT_(boost::posix_time::minutes(5)),
	qhtTime_(0),
	sender_(*pSock_),
	receiver_(*pSock_)
{
	myInfo_.endpoint = pConnector->endpoint();
	myInfo_.agent = pConnector->info().agent;
}
	
G2NodeImpl::~G2NodeImpl()
{
}

void G2NodeImpl::send(const g2::Packet& packet)
{
	sender_.push(packet);
	if (!sender_.sending()) 
		sender_.send(boost::bind(&G2NodeImpl::onSent, shared_from_this(), ba::placeholders::error));
}

void G2NodeImpl::onPacket(const g2::Packet& pk, const bs::error_code& err)
{
	if (!pSock_->is_open()) return;

	if(!err)
	{
		try 
		{ 
			handlePacket(pk);
		}
		catch(std::exception& e)
		{
			verb2::g2 << "Host " << myInfo_.endpoint << " sent a corrupted packet: " << e.what() << std::endl;
			stats_.badPackets++;
		}

		receiver_.receive(boost::bind(&G2NodeImpl::onPacket, shared_from_this(), _1, _2));
	}
	else if(err != ba::error::operation_aborted) 
	{
		verb3::g2 << "G2NodeImpl::onPacket " << myInfo_.endpoint << " " << err.message() << std::endl;
		detachMe();
	}
}

void G2NodeImpl::onSent(const bs::error_code& err)
{
	if (!pSock_->is_open()) return;

	if(!err)
	{
		stats_.sentPackets++;
		if (!sender_.empty())
			sender_.send(boost::bind(&G2NodeImpl::onSent, shared_from_this(), ba::placeholders::error));
	}
	else if(err != ba::error::operation_aborted) 
	{
		verb3::g2 << "G2NodeImpl::onSent " << myInfo_.endpoint << " " << err.message() << std::endl;
		detachMe();
	}
}

void G2NodeImpl::start()
{
	timestamp_ = app::now();
	stats_.startTime = app::now();
	updateQht();
	receiver_.receive(boost::bind(&G2NodeImpl::onPacket, shared_from_this(), _1, _2));
}

void G2NodeImpl::handlePacket(const g2::Packet& pk)
{
	g2::Reader r(pk);
	if(r.type() == g2::LNI)
	{
		while (r.next())
		{
			switch(r.type())
			{
				case g2::GU:
				{
					g2::Reader rc(r.child(), g2::Reader::payload);
					rc.read(myInfo_.guid.bytes(), 16);
					break;
				}
			}
		}

	}

	neighbors_.onPacket(pk, myInfo_.endpoint);

	stats_.goodPackets++;
	timestamp_ = app::now();
}

void G2NodeImpl::updateQht()
{
	if(qhtTime_ == ShareMan::instance().qhtTime()) return;
	qhtTime_ = std::time(0);

	verb2::g2 << "Updating QHT on " << myInfo_.endpoint << std::endl;

	const share::QueryHashTable& qht = ShareMan::instance().qht();

	//sending reset
	g2::Packet reset;
	g2::composeQhtReset(reset, qht.SizeInBits());
	send(reset);

	//creating parts of QHT
	std::vector <g2::Packet> qhtPackets;
	try
	{
		g2::composeQht(ShareMan::instance().qht(), 1024, std::back_inserter(qhtPackets));
	}
	catch (std::exception& e)
	{
		verb1::g2 << "Couldn't make qht packets: " << e.what() << std::endl;
	}

	//sending QHT
	foreach (const g2::Packet& pk, qhtPackets) send(pk);
}


void G2NodeImpl::tick()
{
	if(app::since(timestamp_) > ALIVE_TIMEOUT)
	{
		verb1::g2 << "Hub " << myInfo_.endpoint << " timeout. Disconnecting." << std::endl;
		detachMe();
		return;
	}

	if (periodLNI_.set()) 
	{
		g2::Packet lni;
		g2::composeLni(lni, app::endpoint(), app::guid(), app::vid);
		send(lni);
	}

	if(periodQHT_.set()) updateQht();

	if(periodPing_.set()) 
	{
		g2::Packet pk;
		g2::composePi(pk);
		send(pk);
	}
}

void G2NodeImpl::close()
{
	if(pSock_->is_open()) pSock_->close();
}
	
void G2NodeImpl::detachMe()
{
	close();
	neighbors_.detach(shared_from_this());
}
