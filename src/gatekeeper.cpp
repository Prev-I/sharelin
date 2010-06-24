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
#include "verbose.hpp"
#include "downloadmanager.hpp"
#include "download.hpp"
#include "uploadmanager.hpp"
#include <sstream>
#include "g2net.hpp"

using boost::iequals;

Gatekeeper::Gatekeeper():
	pSock_(new ba::ip::tcp::socket(System::GetIo())),
	timer_(System::GetIo()),
	request_(16 * 1024)
{
}

void Gatekeeper::Start()
{
	timer_.expires_from_now(boost::posix_time::seconds(5));
	timer_.async_wait(boost::bind(&Gatekeeper::Timeout, this, ba::placeholders::error));
	ba::ip::tcp::endpoint ep = pSock_->remote_endpoint();
	endpoint_.address.value = ep.address().to_v4().to_ulong();
	endpoint_.address.Reverse();
	endpoint_.port = ep.port();
	ba::async_read_until( *pSock_, request_, "\r\n\r\n", boost::bind( &Gatekeeper::OnData, this, ba::placeholders::error ) );

	verb.bas << "Accepted incomming connection from " << endpoint_ << verb.flush;
}

void Gatekeeper::Timeout(const bs::error_code& err)
{
	if (err != ba::error::operation_aborted)
		System::GetG2Network()->Detach(shared_from_this());
}

void Gatekeeper::DetachMe()
{
	timer_.cancel();
	System::GetG2Network()->Detach(shared_from_this());
}

void Gatekeeper::Handle()
{
	std::stringstream r(buffer_);
	std::string s;

	r >> s;
	std::cout << "First word: " << s << std::endl;

	if( iequals( s, "GIV" ) )
	{
		std::getline(r, s);
		const std::size_t pos = s.find(':');
		if(pos == std::string::npos) 
			throw std::range_error("GIV without comma");
		std::string hex = s.substr(pos + 1, 2 * 16);
		GUID guid;
		assert(hex.size() == 32);
		Conv::Hex::Decode(hex.begin(), hex.end(), guid.begin());

		std::vector< DownloadPtr > v;
		System::GetDownloadManager()->Dump(std::back_inserter(v));
		for(uint i = 0; i < v.size(); ++i)
			if(v[i]->HandleGIV(pSock_, guid, endpoint_)) 
				break;
		return;
	}
	else if(iequals(s, "GET"))
		System::GetUploadManager()->Accept(this);
	else
		throw std::runtime_error("Unhandled");

}

void Gatekeeper::OnData(const bs::error_code& err)
{
	if(!err) 
	{
		std::copy(std::istreambuf_iterator<char>(&request_), std::istreambuf_iterator<char>(), std::back_inserter(buffer_));
		//std::cout << buffer_ << std::endl;
		try { Handle(); }
		catch( std::exception& e ) 
		{
			verb.bas << "Problem in gatekeeper " << endpoint_ << " " << e.what() << verb.flush;
		}

	}

	if(err != ba::error::operation_aborted)
		DetachMe();
}

