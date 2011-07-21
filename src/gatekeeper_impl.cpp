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

#include "gatekeeper_impl.hpp"
#include "system.hpp"
#include <boost/bind.hpp>
#include <boost/algorithm/string.hpp>
#include "ip.hpp"
#include "downloadmanager.hpp"
#include "download.hpp"
#include "uploadmanager.hpp"
#include <sstream>
#include "gate.hpp"
#include "log.hpp"

using boost::iequals;
using boost::istarts_with;

GatekeeperImpl::GatekeeperImpl():
	pSock_(new ba::ip::tcp::socket(System::GetIo())),
	timer_(System::GetIo()),
	buffer_(BUFFER_SIZE),
	closed_(false)
{
	message_.reserve(BUFFER_SIZE);
}

void GatekeeperImpl::Start()
{
	try
	{
		timer_.expires_from_now(boost::posix_time::seconds(5));
		timer_.async_wait(boost::bind(&GatekeeperImpl::Timeout, boost::static_pointer_cast<GatekeeperImpl>(shared_from_this()), ba::placeholders::error));
		ba::ip::tcp::endpoint ep = pSock_->remote_endpoint();
		endpoint_.address.value = ep.address().to_v4().to_ulong();
		endpoint_.address.Reverse();
		endpoint_.port = ep.port();
		ReadSome();
		logger::adv << "Accepted incomming connection from " << endpoint_ << std::endl;
	}
	catch(std::exception& e)
	{
		logger::adv << "Couldn't start gatekeeper session => " << e.what() << std::endl;
		closed_ = true;
		System::gate()->Detach(shared_from_this());
	}
}

void GatekeeperImpl::Push(Ip::Endpoint endpoint)
{
	timer_.expires_from_now(boost::posix_time::seconds(5));
	timer_.async_wait( boost::bind (
				&GatekeeperImpl::Timeout, 
				boost::static_pointer_cast<GatekeeperImpl>(shared_from_this()), 
				ba::placeholders::error));

	endpoint_ = endpoint;
	ba::ip::tcp::endpoint asioEndpoint(ba::ip::address_v4(endpoint.address.Reversed()), endpoint.port);

	pSock_->async_connect(asioEndpoint, boost::bind(
				&GatekeeperImpl::OnConnected, 
				boost::static_pointer_cast<GatekeeperImpl>(shared_from_this()), 
				ba::placeholders::error));

	logger::adv << "Connecting by push request to " << endpoint_ << std::endl;
}

void GatekeeperImpl::OnConnected(const bs::error_code& err)
{
	if(closed_) return;

	if(!err) 
	{
		logger::bas << "Connected by push to " << endpoint_ << std::endl;
		std::ostream r(&buffer_);
		r << "GIV 0:";
		const GUID guid = System::Guid();
		Conv::Hex::Encode(guid.begin(), guid.end(), std::ostream_iterator<char>(r));
		r << "/\r\n\r\n";
		ba::async_write(*pSock_, buffer_, boost::bind(
					&GatekeeperImpl::OnGreetingSent, 
					boost::static_pointer_cast<GatekeeperImpl>(shared_from_this()), _1
					));
	}
	else if(err != ba::error::operation_aborted)
	{
		logger::dev << "GatekeeperImpl::OnConnected " << endpoint_ << " error => " << err.message() << std::endl;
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
		logger::dev << "GatekeeperImpl::OnGreetingSent " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

void GatekeeperImpl::Close()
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
		logger::adv << "GatekeeperImpl " << endpoint_ << " timed out" << std::endl;
		closed_ = true;
		pSock_->close(); 
		System::gate()->Detach(shared_from_this());
	}
}

void GatekeeperImpl::DetachMe()
{
	closed_ = true;
	timer_.cancel();
	System::gate()->Detach(shared_from_this());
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
	ba::async_read(*pSock_, buffer_, ba::transfer_at_least(1), boost::bind(
				&GatekeeperImpl::OnData, 
				boost::static_pointer_cast<GatekeeperImpl>(shared_from_this()), 
				_1, _2));
}

void GatekeeperImpl::HandleMessage()
{
	const std::string::size_type npos = std::string::npos;
	
	if(istarts_with(message_, "GIV"))
	{
		if(message_.size() >= 6 + 32) 
		{
			logger::adv << "Accepting GIV request from " << endpoint_ << std::endl;
			System::GetDownloadMgr()->AcceptGiv(this); 
			DetachMe();
		}
		else ReadSome();
	}
	else if(istarts_with(message_, "GET"))
	{
		if(message_.find("\r\n\r\n") != npos) 
		{
			logger::adv << "Accepting GET request from " << endpoint_ << std::endl;
			System::GetUploadMgr()->Accept(this);
			DetachMe();
		}
		else ReadSome();
	}
	else
	{
		logger::adv << "Can't handle incomming request from " << endpoint_ << ". Handler not found for " << message_ << std::endl;
		DetachMe();
	}
}

void GatekeeperImpl::OnData(const bs::error_code& err, std::size_t length)
{
	if(closed_) return;

	if(!err) 
	{
		BufferToMessage();

		try { HandleMessage(); }
		catch(std::exception& e)
		{
			logger::adv << "Can't handle incomming request from " << endpoint_ << ". Error in handler " << e.what() << std::endl;
			DetachMe();
		}
			
	} 
	else if(err != ba::error::operation_aborted)
	{
		logger::dev << "GatekeeperImpl::OnData " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

