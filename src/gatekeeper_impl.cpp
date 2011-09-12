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

#include <sstream>

#include <boost/bind.hpp>
#include <boost/algorithm/string.hpp>

#include "app.hpp"
#include "gatekeeper_impl.hpp"
#include "conv/conv.hpp"
#include "guid.hpp"
#include "ip.hpp"
#include "gate.hpp"
#include "verb.hpp"

using boost::iequals;
using boost::istarts_with;

int Gatekeeper::instances = 0;

GatekeeperImpl::GatekeeperImpl(Gate* pGate):
	pGate_(pGate),
	pSock_(new TcpSocket(app::io())),
	timer_(app::io()),
	buffer_(BUFFER_SIZE),
	closed_(false)
{
	message_.reserve(BUFFER_SIZE);
	Gatekeeper::instances++;
}

GatekeeperImpl::~GatekeeperImpl()
{
	--Gatekeeper::instances;
}

void GatekeeperImpl::Start()
{
	try
	{
		timer_.expires_from_now(boost::posix_time::seconds(5));
		timer_.async_wait(boost::bind(&GatekeeperImpl::Timeout, shared_from_this(), ba::placeholders::error));
		ba::ip::tcp::endpoint ep = pSock_->remote_endpoint();
		endpoint_.address.value = ep.address().to_v4().to_ulong();
		endpoint_.address.reverse();
		endpoint_.port = ep.port();
		ReadSome();
		verb2::net << "Accepted incomming connection from " << endpoint_ << std::endl;
	}
	catch(std::exception& e)
	{
		verb2::net << "Couldn't start gatekeeper session => " << e.what() << std::endl;
		closed_ = true;
		pGate_->detach(shared_from_this());
	}
}

void GatekeeperImpl::Push(ip::Endpoint endpoint)
{
	timer_.expires_from_now(boost::posix_time::seconds(5));
	timer_.async_wait( boost::bind ( &GatekeeperImpl::Timeout, shared_from_this(), ba::placeholders::error));

	endpoint_ = endpoint;
	ba::ip::tcp::endpoint asioEndpoint(ba::ip::address_v4(endpoint.address.reversed()), endpoint.port);

	pSock_->async_connect(asioEndpoint, boost::bind( &GatekeeperImpl::OnConnected, shared_from_this(), ba::placeholders::error));

	verb2::net << "Connecting by push request to " << endpoint_ << std::endl;
}

void GatekeeperImpl::OnConnected(const bs::error_code& err)
{
	if(closed_) return;

	if(!err) 
	{
		verb1::net << "Connected by push to " << endpoint_ << std::endl;
		std::ostream r(&buffer_);
		r << "GIV 0:";
		const Guid guid = app::guid();
		conv::Hex::encode(guid.begin(), guid.end(), std::ostream_iterator<char>(r));
		r << "/\r\n\r\n";
		ba::async_write(*pSock_, buffer_, boost::bind( &GatekeeperImpl::OnGreetingSent, shared_from_this(), _1));
	}
	else if(err != ba::error::operation_aborted)
	{
		verb3::net << "GatekeeperImpl::OnConnected " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

void GatekeeperImpl::OnGreetingSent(const bs::error_code& err)
{
	if(closed_) return;

	if(!err)
	{
		ReadSome();
	}
	else if(err != ba::error::operation_aborted)
	{
		verb3::net << "GatekeeperImpl::OnGreetingSent " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

void GatekeeperImpl::close()
{
	if(!closed_)
	{
		closed_ = true;
		timer_.cancel(); 
		if(pSock_->is_open()) pSock_->close(); 
	}
}

void GatekeeperImpl::Timeout(const bs::error_code& err)
{
	if (!closed_ && err != ba::error::operation_aborted)
	{
		verb2::net << "Gatekeeper " << endpoint_ << " timed out" << std::endl;
		closed_ = true;
		pSock_->close(); 
		pGate_->detach(shared_from_this());
	}
}

void GatekeeperImpl::DetachMe()
{
	closed_ = true;
	timer_.cancel();
	pGate_->detach(shared_from_this());
}

void GatekeeperImpl::BufferToMessage()
{
	std::istream r(&buffer_);
	while(r.good())
	{
		const char c = r.get();
		if(r.good()) message_.push_back(c);
	}
}

void GatekeeperImpl::ReadSome()
{
	ba::async_read(*pSock_, buffer_, ba::transfer_at_least(1), boost::bind( &GatekeeperImpl::OnData, shared_from_this(), _1, _2));
}

void GatekeeperImpl::HandleMessage()
{
	const std::string::size_type npos = std::string::npos;
	
	if(istarts_with(message_, "GIV"))
	{
		if(message_.size() >= 6 + 32) 
		{
			verb2::net << "Accepting GIV request from " << endpoint_ << std::endl;
			pGate_->onGiv(shared_from_this());
			DetachMe();
		}
		else ReadSome();
	}
	else if(istarts_with(message_, "GET"))
	{
		if(message_.find("\r\n\r\n") != npos) 
		{
			verb2::net << "Accepting GET request from " << endpoint_ << std::endl;
			pGate_->onGet(shared_from_this());
			DetachMe();
		}
		else ReadSome();
	}
	else
	{
		verb2::net << "Can't handle incomming request from " << endpoint_ << ". Handler not found for " << message_ << std::endl;
		DetachMe();
	}
}

void GatekeeperImpl::OnData(const bs::error_code& err, std::size_t length)
{
	if(closed_) return;

	if(!err) 
	{
		BufferToMessage();

		try 
		{ 
			HandleMessage(); 
		}
		catch(std::exception& e)
		{
			verb2::net << "Can't handle incomming request from " << endpoint_ << ". Error in handler " << e.what() << std::endl;
			DetachMe();
		}
			
	} 
	else if(err != ba::error::operation_aborted)
	{
		verb3::net << "GatekeeperImpl::OnData " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

