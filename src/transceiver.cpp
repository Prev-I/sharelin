/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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

#include "transceiver.hpp"
#include "g2packet.hpp"
#include "misc.hpp"
#include <iostream>
#include "g2net.hpp"
#include "verbose.hpp"
#include <boost/bind.hpp>

extern Verbose verb;

Transceiver::Transceiver(ba::io_service& io, G2Net& net):
	io_(io),
	socket_(io, ba::ip::udp::v4()),
	timer_(io, boost::posix_time::seconds(1)),
	g2net_(net), 
	sending_(false)
{
}

void Transceiver::Start(uint16 port)
{
	std::cout << "Starting transceiver on port: " << port << std::endl;

	socket_.bind(ba::ip::udp::endpoint(ba::ip::udp::v4(), port));
	socket_.async_receive_from(ba::buffer(receiveBuffer_, BUFFER_SIZE), sender_, 
			boost::bind(&Transceiver::OnReceived, this, ba::placeholders::error, ba::placeholders::bytes_transferred));
	timer_.async_wait(boost::bind(&Transceiver::OnTimer, this));
}

void Transceiver::OnReceived(const bs::error_code& err, std::size_t bytesReceived)
{
//	std::cout << "TRANSCEIVER: got something" << std::endl;
	Udp::Header header;
	Net::Endpoint endpoint(sender_.address().to_v4().to_ulong(), sender_.port());
	endpoint.ip.Reverse();

	if(!err && bytesReceived >= Udp::HEADER_SIZE && header.Unpack(receiveBuffer_))
	{
		if(bytesReceived == Udp::HEADER_SIZE || header.totalParts == 0)
			departure_.Acknowlege(header.id, header.partNumber);
		else 
		{
//			std::cout << "TRANSCEIVER: got NOT ACK" << std::endl;
			if(header.acknowledge)
			{
				Udp::Header ackHeader = header;
				ackHeader.deflate = false;
				ackHeader.acknowledge =false;
				ackHeader.totalParts = 0;
				departure_.Put(ackHeader, endpoint);
			}

			arrival_.Put(receiveBuffer_, receiveBuffer_ + bytesReceived, endpoint);

			G2::Packet pk;
			if(arrival_.Get(pk, endpoint))
			{
				g2net_.OnPacket(pk, endpoint, Net::Protocol::UDP);
			}

		}
	}
	else
		verb.fix << "G2Transceiver::OnReceived error" << verb.flush;

	socket_.async_receive_from(ba::buffer(receiveBuffer_, BUFFER_SIZE), sender_, 
			boost::bind(&Transceiver::OnReceived, this, ba::placeholders::error, ba::placeholders::bytes_transferred));
}

void Transceiver::Send(const G2::Packet& packet, Net::Endpoint endpoint)
{
	departure_.Put(packet, endpoint);	
}

void Transceiver::OnTimer()
{
	if(!sending_) Dispatch();

	timer_.expires_from_now(boost::posix_time::seconds(1));
	timer_.async_wait(boost::bind(&Transceiver::OnTimer, this));
}

void Transceiver::Dispatch()
{
	assert(!sending_);

	Net::Endpoint endpoint;
	const std::size_t size = departure_.Get(sendBuffer_, endpoint);
	if(size > 0)
	{
		sending_ = true;
		socket_.async_send_to(ba::buffer(sendBuffer_, size), ba::ip::udp::endpoint(ba::ip::address_v4(endpoint.ip.Reversed()), endpoint.port), 
				boost::bind(&Transceiver::OnSent, this, ba::placeholders::error, ba::placeholders::bytes_transferred));
	}
}

void Transceiver::OnSent(const bs::error_code& err, std::size_t bytesSent)
{
	if(err)
		verb.fix << "Problem in transceiver" << verb.flush;

	sending_ = false;

	Dispatch();
}
