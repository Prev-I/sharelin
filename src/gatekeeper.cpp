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
#include "application.hpp"
#include <boost/bind.hpp>
#include "g2net.hpp"
#include <boost/algorithm/string.hpp>
#include "ip.hpp"
#include "verbose.hpp"
#include "downloadmanager.hpp"
#include "download.hpp"

Gatekeeper::Gatekeeper(Application& app):
	app_(app),
	socket_(app.io),
	timer_(app.io),
	buffer_(8 * 1024)
{
}

void Gatekeeper::Start()
{
	timer_.expires_from_now(boost::posix_time::seconds(5));
	timer_.async_wait(boost::bind(&Gatekeeper::Timeout, this, ba::placeholders::error));
	ba::ip::tcp::endpoint ep = socket_.remote_endpoint();
	endpoint_.address.value = ep.address().to_v4().to_ulong();
	endpoint_.address.Reverse();
	endpoint_.port = ep.port();
	ReadSome();

	 verb.bas << "Accepted incomming connection from " << endpoint_ << " " << socket_.remote_endpoint() << verb.flush;
}

void Gatekeeper::ReadSome()
{
	ba::async_read(socket_, buffer_, ba::transfer_at_least(1), boost::bind(&Gatekeeper::OnData, this, ba::placeholders::error));
}

void Gatekeeper::Timeout(const bs::error_code& err)
{
	if (err != ba::error::operation_aborted)
		app_.pNet->Detach(shared_from_this());
}

void Gatekeeper::DetachMe()
{
	timer_.cancel();
	app_.pNet->Detach(shared_from_this());
}

bool Gatekeeper::Translate()
{
	if(boost::istarts_with(request_, "GIV "))
	{
		std::size_t pos = request_.find(':');
		if(pos == std::string::npos)
		{
			if(request_.size() > 6) throw std::runtime_error("parse error");
			return false;
		}
		if(pos + 1 + 2 * 16 >= request_.size()) return false;
		std::string hex = request_.substr(pos + 1, 2 * 16);
		GUID guid;
		assert(hex.size() == 32);
		Conv::Hex::Decode(hex.begin(), hex.end(), guid.begin());

		std::vector< DownloadPtr > v;
		app_.pDownloadMan->Dump(std::back_inserter(v));
		for(uint i = 0; i < v.size(); ++i)
			if(v[i]->HandleGIV(socket_, guid, endpoint_)) break;
	}
	return true;
}

void Gatekeeper::OnData(const bs::error_code& err)
{
	if(!err)
	{
		std::istream r(&buffer_);
		while(buffer_.size()) request_.push_back(r.get());
		try { 
			if(Translate()) DetachMe();
			else ReadSome();
		}
		catch( std::exception& e ) 
		{
			socket_.close();
			DetachMe();
		}

	}
	else if(err != ba::error::operation_aborted)
	{
		DetachMe();
	}
}

