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
#include "application.hpp"
#include "settings.hpp"

Downloader::Downloader(Application& app, Download& dl, const std::string& uri, IP::Endpoint endpoint, SharedFile file):
	app_(app),
	download_(dl),
	fileUri_(uri),
	socket_(app.io),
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
	download_.OnIdle(shared_from_this());
}

void Downloader::DetachMe()
{
	socket_.close();
	download_.Detach(shared_from_this());
}

void Downloader::FetchFile()
{
	status_ = FETCH_FILE;
	const file_offset_t maxLength = 256 * 1024; //TODO make it better

	if(download_.GetFileMap()->GetEmptyPart(fileRange_, maxLength, ranges_.begin(), ranges_.end()))
	{
		std::ostream r(&request_);
		r << "GET " << fileUri_ << " HTTP/1.1" << "\r\n";
		r << "Range: bytes=" << fileRange_.FirstByte() << "-";
		if(fileRange_.Length()) r << fileRange_.LastByte();
		r << "\r\n";
		ComposeCommonHeaders(r);
		r << "\r\n";
		ba::async_write(socket_, request_, boost::bind(&Downloader::OnFileReply, this, ba::placeholders::error));
	}
	else
	{
		DetachMe();
	}
}

void Downloader::OnFileReply(const bs::error_code& err)
{
}

void Downloader::ComposeCommonHeaders(std::ostream& ostr)
{
	ostr << "Host: " << endpoint_.ToString() << "\r\n";
	ostr << "Connection: Keep-Alive" << "\r\n";
	ostr << "X-Features: g2/1.0" << "\r\n";
	ostr << "X-Queue: 0.1" << "\r\n";
	ostr << "User-Agent: " << Ident::fullname << "\r\n";
	ostr << "X-Nick: " << app_.pSettings->general.userName << "\r\n";
}

void Downloader::FetchTiger()
{
}

bool Downloader::HasTiger()
{
	return true;
}

