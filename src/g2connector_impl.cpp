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

#include <iostream>

#include <boost/bind.hpp>
#include <boost/algorithm/string.hpp>

#include "g2connector_impl.hpp"
#include "app.hpp"
#include "hubcache.hpp"
#include "appdefs.hpp"
#include "g2net.hpp"
#include "log.hpp"

using boost::iequals;

namespace {

void ExtractHubs(const std::string& line)
{
	std::stringstream s(line);
	std::string hub;
	while(std::getline(s, hub, ','))
	{
		std::size_t pos = hub.find(' ');
		if(pos == std::string::npos) continue;

		Ip::Endpoint endpoint;
		if(endpoint.FromString(hub.substr(0, pos)))
		{
			app::GetHubCache()->Touch(endpoint);
		}
		//FIXME timestamp
	}
}

}

G2ConnectorImpl::G2ConnectorImpl():
	pSocket_(new ba::ip::tcp::socket(app::io())),
	timer_(app::io()),
	request_(64 * 1024),
	reply_(64 * 1024),
	connecting_(false),
	closed_(false)
{
}

void G2ConnectorImpl::Start(Ip::Endpoint e)
{
	endpoint_ = e;
	logger::adv << "Connecting to hub " << endpoint_ << std::endl;

	connecting_ = true;

	timer_.expires_from_now(boost::posix_time::seconds(5));
	timer_.async_wait(boost::bind(&G2ConnectorImpl::OnTimeout, shared_from_this(), ba::placeholders::error));

	ba::ip::tcp::endpoint ep(ba::ip::address_v4(endpoint_.address.Reversed()), endpoint_.port);
	pSocket_->async_connect(ep, boost::bind(&G2ConnectorImpl::OnConnected, shared_from_this(), ba::placeholders::error));
}

void G2ConnectorImpl::OnConnected(const bs::error_code& err)
{
	//if(closed_) return;

	if(!err)
	{
		assert(!closed_);
		connecting_ = false;

		logger::adv << "Connected to " << endpoint_ << std::endl;

		std::ostream r(&request_);
		r << "GNUTELLA CONNECT/0.6\r\n";

		const Ip::Endpoint self = app::selfEndpoint();
		if(!self.Empty()) r << "Listen-IP: " << self << "\r\n";

		r << "Remote-IP: " << endpoint_.address << "\r\n";
		r << "User-Agent: " << app::fullname << "\r\n";
		r << "Accept: application/x-gnutella2\r\n";
		r << "X-Hub: False\r\n";
		r << "X-Hub-Needed: True\r\n";
		r << "\r\n";

		ba::async_write(*pSocket_, request_, 
				boost::bind(
					&G2ConnectorImpl::OnGreetingSent, shared_from_this(), ba::placeholders::error)
				);
	}
	else if(err != ba::error::operation_aborted)
	{
		logger::dev << "G2ConnectorImpl::OnConnected " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

void G2ConnectorImpl::OnGreetingSent(const bs::error_code& err)
{
//	if(closed_) return;

	if(!err)
	{
		assert(!closed_);
		assert(request_.size() == 0);
		ba::async_read_until(*pSocket_, reply_, "\r\n\r\n", 
				boost::bind(&G2ConnectorImpl::OnGreetingResponse, shared_from_this(), ba::placeholders::error));
	}
	else if(err != ba::error::operation_aborted)
	{
		logger::dev << "G2ConnectorImpl::OnGreetingSent " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

void G2ConnectorImpl::OnGreetingResponse(const bs::error_code& err)
{
//	if(closed_) return;
	
	if(err)
	{
		logger::bas << "G2ConnectorImpl::OnGreetingResponse " << endpoint_ << " error => " << err.message() << std::endl;
		if(err == ba::error::operation_aborted) return;

		logger::dev << "G2ConnectorImpl::OnGreetingResponse " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
		return;
	}

	assert(!err);
	if(closed_)
	{
		logger::bas << "G2ConnectorImpl is closed! " << endpoint_ << " error => " << err.message() << std::endl;
		if(pSocket_->is_open()) 
			logger::bas << "Socket is opened " << endpoint_ << std::endl;
		else
			logger::bas << "Socket is closed " << endpoint_ << std::endl;

		std::cout << "Buffer size: " << reply_.size() << std::endl;
		std::istream r(&reply_);
		while(r.good())
		{
			char c = r.get();
			if(r.good()) std::cout << c;
		}
		std::cout << std::endl;
		assert(0);
	}

	assert(!closed_);

	try { HandleReply(); }
	catch(std::exception& e)
	{
		logger::adv << "Connect to hub " << endpoint_ << " failed => " << e.what() << std::endl;
		DetachMe();
		return;
	}
}
	
void G2ConnectorImpl::HandleReply()
{
	std::istream r(&reply_);
	std::string line;
	uint code;
	std::string message;

	if(!(r >> line >> code))
		throw std::runtime_error("First line parsing error");
	if(!iequals(line, "GNUTELLA/0.6"))
		throw std::runtime_error("Not G2 host");
	std::getline(r, message);

	while(std::getline(r, line) && line != "\r")
	{
		std::stringstream s(line);
		std::string header;
		std::string value;
		s >> header;
		std::getline(s, value);

		if(iequals(header, "Remote-IP:"))
		{
			selfAddress_.FromString(value);
		}
		else if(iequals(header, "X-Try-Hubs:"))
			ExtractHubs(value);
	}

	if(code == 200)
	{
		std::ostream r(&request_);
		r << "GNUTELLA/0.6 200 OK\r\n";
		r << "Content-Type: application/x-gnutella2\r\n";
		r << "X-Hub: False\r\n";
		r << "\r\n";
		ba::async_write(*pSocket_, request_, boost::bind(&G2ConnectorImpl::OnG2Connected, shared_from_this(), ba::placeholders::error));
	}
	else throw std::runtime_error(message);
}

void G2ConnectorImpl::OnG2Connected(const bs::error_code& err)
{
//	if(closed_) return;

	if(!err)
	{
		assert(!closed_);
		timer_.cancel();
		app::GetNetwork()->OnHubConnected(shared_from_this());
	}
	else if(err != ba::error::operation_aborted)
	{
		DetachMe();
	}
}

void G2ConnectorImpl::OnTimeout(const bs::error_code& err)
{
//	if(closed_) return;

	if(!err)
	{
		assert(!closed_);
		logger::adv << "Connection to hub " << endpoint_ << " timed out" << std::endl;
		boost::system::error_code ignored_ec;
	    	pSocket_->shutdown(ba::ip::tcp::socket::shutdown_both, ignored_ec);	
		if(ignored_ec) logger::bas << "1: OnTimeout " << endpoint_  << "=>" << ignored_ec.message() << std::endl;
		pSocket_->close(ignored_ec);
		if(ignored_ec) logger::bas << "2: OnTimeout " << endpoint_  << "=>" << ignored_ec.message() << std::endl;
		closed_ = true;
		DetachMe();
	}
	else if(err != ba::error::operation_aborted)
	{
		logger::dev << "G2ConnectorImpl::OnTimer " << endpoint_ << " error => " << err.message() << std::endl;
	}
}

void G2ConnectorImpl::Close()
{
	if(!closed_)
	{	
		logger::dev << "Closing socket " << endpoint_ << std::endl;
		boost::system::error_code ignored_ec;
	    	pSocket_->shutdown(ba::ip::tcp::socket::shutdown_both, ignored_ec);	
		if(ignored_ec) logger::bas << "1: OnTimeout " << endpoint_  << "=>" << ignored_ec.message() << std::endl;
		bs::error_code err;
		if(pSocket_->is_open()) pSocket_->close(err);
		if(err) logger::adv << "There was an error closing socket of G2ConnectorImpl " << endpoint_ << std::endl;
		timer_.cancel();
		closed_ = true;
	}
}

void G2ConnectorImpl::DetachMe()
{
	logger::dev << "Detaching socket " << endpoint_ << std::endl;
	Close();
	boost::shared_ptr<G2Connector> me = shared_from_this();
	app::GetNetwork()->Detach(me);
}

