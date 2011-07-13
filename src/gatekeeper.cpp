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

#include "gatekeeper.hpp"
#include "system.hpp"
#include <boost/bind.hpp>
#include <boost/algorithm/string.hpp>
#include "ip.hpp"
#include "downloadmanager.hpp"
#include "download.hpp"
#include "uploadmanager.hpp"
#include <sstream>
#include "g2net.hpp"
#include "log.hpp"

using boost::iequals;
using boost::istarts_with;

Gatekeeper::Gatekeeper():
	pSock_(new ba::ip::tcp::socket(System::GetIo())),
	timer_(System::GetIo()),
	buffer_(BUFFER_SIZE),
	closed_(false)
{
	message_.reserve(BUFFER_SIZE);
}

void Gatekeeper::Start()
{
	try
	{
		timer_.expires_from_now(boost::posix_time::seconds(5));
		timer_.async_wait(boost::bind(&Gatekeeper::Timeout, shared_from_this(), ba::placeholders::error));
		ba::ip::tcp::endpoint ep = pSock_->remote_endpoint();
		endpoint_.address.value = ep.address().to_v4().to_ulong();
		endpoint_.address.Reverse();
		endpoint_.port = ep.port();
		ba::async_read(*pSock_, buffer_, ba::transfer_at_least(3),  boost::bind(&Gatekeeper::OnData, shared_from_this(), _1, _2));
		Log::adv << "Accepted incomming connection from " << endpoint_ << std::endl;
	}
	catch(std::exception& e)
	{
		Log::adv << "Couldn't start gatekeeper session => " << e.what() << std::endl;
		closed_ = true;
		System::GetNetwork()->Detach(shared_from_this());
	}
}

void Gatekeeper::Push(Ip::Endpoint endpoint)
{
	timer_.expires_from_now(boost::posix_time::seconds(5));
	timer_.async_wait(boost::bind(&Gatekeeper::Timeout, shared_from_this(), ba::placeholders::error));
	endpoint_ = endpoint;
	ba::ip::tcp::endpoint asioEndpoint(ba::ip::address_v4(endpoint.address.Reversed()), endpoint.port);
	pSock_->async_connect(asioEndpoint, boost::bind(&Gatekeeper::OnConnected, shared_from_this(), ba::placeholders::error));
	Log::adv << "Connecting by push request to " << endpoint_ << std::endl;
}

void Gatekeeper::OnConnected(const bs::error_code& err)
{
	if(closed_) return;

	if(!err) 
	{
		Log::bas << "Connected by push to " << endpoint_ << std::endl;
		std::ostream r(&buffer_);
		r << "GIV 0:";
		const GUID guid = System::Guid();
		Conv::Hex::Encode(guid.begin(), guid.end(), std::ostream_iterator<char>(r));
		r << "/\r\n";
		ba::async_write(*pSock_, buffer_, boost::bind(&Gatekeeper::OnGreetingSent, shared_from_this(), _1));
	}
	else if(err != ba::error::operation_aborted)
	{
		Log::dev << "Gatekeeper::OnConnected " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

void Gatekeeper::OnGreetingSent(const bs::error_code& err)
{
	if(closed_) return;

	if(!err)
	{
		ba::async_read(*pSock_, buffer_, ba::transfer_at_least(3), boost::bind(&Gatekeeper::OnData, shared_from_this(), _1, _2));
	}
	else if(err != ba::error::operation_aborted)
	{
		Log::dev << "Gatekeeper::OnGreetingSent " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

void Gatekeeper::Close()
{
	if(!closed_)
	{
		closed_ = true;
		timer_.cancel(); 
		if(pSock_->is_open()) pSock_->close(); 
	}
}

void Gatekeeper::Timeout(const bs::error_code& err)
{
	if (!closed_ && err != ba::error::operation_aborted)
	{
		Log::adv << "Gatekeeper " << endpoint_ << " timed out" << std::endl;
		closed_ = true;
		pSock_->close(); 
		System::GetNetwork()->Detach(shared_from_this());
	}
}

void Gatekeeper::DetachMe()
{
	closed_ = true;
	timer_.cancel();
	System::GetNetwork()->Detach(shared_from_this());
}

void Gatekeeper::Dispatch()
{
	if(istarts_with(message_, "GIV")) System::GetDownloadMgr()->AcceptGiv(this); 
	else if(istarts_with(message_, "GET")) System::GetUploadMgr()->Accept(this);
	else assert(!"can't be here");

	DetachMe();
}

void Gatekeeper::ReadUntil(const std::string& s)
{
	if(message_.find(s) != std::string::npos) Dispatch();
	else ba::async_read_until(*pSock_, buffer_, s, bind(&Gatekeeper::OnMessageReceived, shared_from_this(), ba::placeholders::error));
}

void Gatekeeper::OnMessageReceived(const bs::error_code& err)
{
	if(closed_) return;

	if(!err)
	{	
		BufferToMessage();
		Dispatch();
	}
	else if(err != ba::error::operation_aborted)
	{
		Log::dev << "Gatekeeper::OnMessageReceived " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

void Gatekeeper::BufferToMessage()
{
	std::istream r(&buffer_);
	while(r.good())
	{
		const char c = r.get();
		if(r.good()) message_.push_back(c);
	}
}

void Gatekeeper::OnData(const bs::error_code& err, std::size_t length)
{
	if(closed_) return;

	if(!err) 
	{
		BufferToMessage();

		if(istarts_with(message_, "GIV")) ReadUntil("\r\n");
		else if(istarts_with(message_, "GET")) ReadUntil("\r\n\r\n");
		else
		{
			Log::adv << "Can't handle incomming request from " << endpoint_ << ". Handler not found for " << message_ << std::endl;
			DetachMe();
		}
	}

	if(err != ba::error::operation_aborted)
	{
		Log::dev << "Gatekeeper::OnData " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

