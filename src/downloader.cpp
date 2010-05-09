/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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

#include "downloader.hpp"
#include <boost/bind.hpp>
#include "verbose.hpp"
//#include "misc.hpp"
//#include "identity.hpp"
#include <boost/algorithm/string.hpp>
//#include <stdexcept>
#include "identity.hpp"
#include "time.hpp"
#include <assert.h>
#include "download.hpp"

Downloader::Downloader(Download& dl, ba::io_service& io, IP::Endpoint endpoint, SharedFile file):
	download_(dl),
	io_(io),
	socket_(io),
	endpoint_(endpoint),
	file_(file)
{
	ba::ip::tcp::endpoint asioEndpoint(ba::ip::address_v4(endpoint.ip.Reversed()), endpoint.port);
	socket_.async_connect(asioEndpoint, boost::bind(&Downloader::OnConnected, this, ba::placeholders::error));
	status_ = CONNECT;
	timestamp_ = Time::Now();
}

void Downloader::OnTimer()
{
	if(status_ == CONNECT && Time::Since(timestamp_) > CONNECT_EXPIRED) 
		DetachMe();
}

void Downloader::OnConnected(const bs::error_code& err)
{
	timestamp_ = Time::Now();
	GetTask();
}

void Downloader::DetachMe()
{
	socket_.close();
	download_.Detach(shared_from_this());
}

void Downloader::GetTask()
{
}

