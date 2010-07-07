/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Sharelin Project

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

#include "discovery.hpp"
#include "identity.hpp"
#include "hubcache.hpp"
#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include <fstream>
#include "url.hpp"
#include <vector>
#include "ip.hpp"
#include <assert.h>
#include "settings.hpp"
#include "system.hpp"

using boost::posix_time::seconds;

Discovery::Discovery(ba::io_service& io):
	socket_(io), 
	resolver_(io), 
	active_(true), 
	response_(RESPONSE_MAX_SIZE),
	timer_(io),
	status_(IDLE),
	buffer_(RESPONSE_MAX_SIZE)
{
}

void Discovery::Start()
{
	Load();
	ScheduleRound();
}

void Discovery::ScheduleRound()
{
	status_ = IDLE;
	timer_.expires_from_now(seconds(1));
	timer_.async_wait(boost::bind(&Discovery::StartRound, shared_from_this(), _1));
}

void Discovery::StartRound(const bs::error_code& err)
{
	if(status_ == CLOSED || err == ba::error::operation_aborted) return;

	if(System::GetHubCache()->Size() > 10)
	{
		ScheduleRound();
		return;
	}

	if(err)
	{
		System::LogBas() << "Error in Discovery timer: " << err.message() << std::endl;
		System::LogBas() << "Discovery service will be disabled." << std::endl;
		status_ = CLOSED;	
		return;
	}

	message_.clear();

	std::vector<std::string> goodCaches;
	for(Caches::iterator i = caches_.begin(); i != caches_.end(); ++i)
	{
		const WebCache& c = i->second;
		if(!c.banned && System::Now() - c.timestamp > REST_TIME)
			goodCaches.push_back(c.address);
	}

	if(goodCaches.empty())
	{
		LoadDefaults();
		for(Caches::iterator i = caches_.begin(); i != caches_.end(); ++i)
			goodCaches.push_back(i->second.address);
	}
		
	assert(!goodCaches.empty());

	address_ = goodCaches[rand() % goodCaches.size()];
	try 
	{ 
		Connect(); 
	}
	catch(std::exception& r)
	{
		System::LogBas() << "Couldn't start connection to: " << address_ << " Reason: " << r.what() << std::endl;
		caches_[address_].banned = true;
		ScheduleRound();
	}

}

void Discovery::Connect()
{
	url::Locator locator;
	if(locator.FromString(address_))
	{
		if(locator.port == 0) locator.port = 80;

		locator.query = "net=gnutella2&support=1&get=1&client=" + std::string(Ident::vendor) + std::string(Ident::version);
		std::ostream s(&request_);
		s << "GET " << locator.FormatQuery() << " HTTP/1.0\r\n";
		s << "Host: " << locator.host << "\r\n";
		s << "User-Agent: " << Ident::fullname << "\r\n";
		s << "Conection: close\r\n";
		s << "\r\n";

		System::LogBas() << "Discovery started for: " << locator.Format() << std::endl;
		ba::ip::tcp::resolver::query query(locator.host, boost::lexical_cast<std::string>(locator.port));
		resolver_.async_resolve(query, boost::bind(&Discovery::OnResolved, shared_from_this(), ba::placeholders::error, ba::placeholders::iterator));
		timer_.expires_from_now(seconds(10));
		timer_.async_wait(boost::bind(&Discovery::Timeout, shared_from_this(), _1));
		status_ = RESOLVE;
	}
	else throw std::runtime_error("Can't build locator");
}

void Discovery::Timeout(const bs::error_code& err)
{
	if(status_ == CLOSED || err == ba::error::operation_aborted) return;

	switch (status_)
	{
		case RESOLVE: 
		{
			System::LogBas() << "Timeout during resolving " << address_ << std::endl;
			resolver_.cancel(); 
			break;
		}
		case CONNECT: 
		{
			System::LogBas() << "Timeout during connecting to " << address_ << std::endl;
			socket_.cancel(); 
			break;
		}
		case SESSION: 
		{
			System::LogBas() << "Timeout during web cache session: " << address_ << std::endl;
			socket_.cancel(); 
			break;
		}
		case IDLE: case CLOSED: assert(!"Can't be there"); break;
	}

	if(err)
	{
		System::LogBas() << "Discovery timer failed!" << std::endl;
		status_ = CLOSED;
	}
	else ScheduleRound();
}

void Discovery::OnResolved(const bs::error_code& err, ba::ip::tcp::resolver::iterator iEndpoint)
{
	if(status_ == CLOSED || err == ba::error::operation_aborted) return;

	timer_.cancel();

	if(err)
	{
		System::LogBas() << "Error resolving " << address_ << std::endl;
		caches_[address_].banned = true;
		ScheduleRound();
	}
	else
	{
		ba::ip::tcp::endpoint endpoint = *iEndpoint;
		System::LogBas() << "Resolved GWebCache ( " << address_ << " ) endpoint: " << endpoint << std::endl;
		socket_.async_connect(endpoint, boost::bind(&Discovery::OnConnected, shared_from_this(), ba::placeholders::error, ++iEndpoint));
		timer_.expires_from_now(seconds(10));
		timer_.async_wait(boost::bind(&Discovery::Timeout, shared_from_this(), _1));
		status_ = CONNECT;
	}
}

void Discovery::OnConnected(const bs::error_code& err, ba::ip::tcp::resolver::iterator iEndpoint)
{
	if(status_ == CLOSED || err == ba::error::operation_aborted) return;

	if(err)
	{
		socket_.close();

		if(iEndpoint != ba::ip::tcp::resolver::iterator())
		{
			ba::ip::tcp::endpoint endpoint = *iEndpoint;
			socket_.async_connect(endpoint, boost::bind(&Discovery::OnConnected, shared_from_this(), ba::placeholders::error, ++iEndpoint));
		}
		else
		{
			caches_[address_].banned = true;
			System::LogBas() << "Couldn't connect to web cache: " << address_ << std::endl;
			ScheduleRound();
		}
	}
	else
	{
		ba::async_write(socket_, request_, boost::bind(&Discovery::OnWrite, shared_from_this(), ba::placeholders::error));
		status_ = SESSION;
	}
}

void Discovery::SessionFailed()
{
	caches_[address_].banned = true;
	timer_.cancel();
	ScheduleRound();
}

void Discovery::OnWrite(const bs::error_code& err)
{
	if(status_ == CLOSED || err == ba::error::operation_aborted) return;

	if(err)
	{
		System::LogBas() << "Web cache ( " << address_ << " ) send error: " << err.message() << std::endl;
		SessionFailed();
	}
	else
		socket_.async_read_some(ba::buffer(buffer_), boost::bind(&Discovery::OnData, shared_from_this(), _1, _2)); 
}

void Discovery::OnData(const bs::error_code& err, std::size_t length)
{
	if(status_ == CLOSED || err == ba::error::operation_aborted) return;

	if(!err)
	{
		std::copy(buffer_.begin(), buffer_.end(), std::back_inserter(message_));
		if(message_.size() > RESPONSE_MAX_SIZE)
		{
			System::LogBas() << "Web cache " << address_ << " output is too large." << std::endl;
			SessionFailed();
			return;
		}

		socket_.async_read_some(ba::buffer(buffer_), boost::bind(&Discovery::OnData, shared_from_this(), _1, _2)); 
	}
	else if(err == ba::error::eof)
	{
		try { HandleMessage(); }
		catch(std::exception& r)
		{
			System::LogBas() << "Couldn't handle web cache ( " << address_ << " reply." << std::endl;
			caches_[address_].banned = true;
		}
		timer_.cancel();
		ScheduleRound();
	}
	else
	{
		System::LogBas() << "Data receive error from web cache ( " << address_ << " Error: " << err.message() << std::endl;
		SessionFailed();
	}
}

void Discovery::HandleMessage()
{
	std::stringstream r(message_);
	std::string line;
	r >> line; //skip version
	r >> line; //code
	if(line != "200")
		throw std::runtime_error("Bad reply code: " + line);

	while(std::getline(r, line) && line != "\r") /* =) */ ;

	typedef std::map<ip::Endpoint, uint> Endpoints;
	typedef std::map<std::string, uint> WebCaches;

	Endpoints hubs;
	WebCaches webcaches;

	bool g2support = false;
	uint32 period = 0;
	while(std::getline(r, line))
	{
		boost::replace_all(line, "|", " ");
		std::stringstream s(line);
		char prefix;
		s >> prefix;
		switch(prefix)
		{
			case 'I': case'i':
			{
				std::string tag;
				std::string val;
				if(s >> tag >> val)
				{
					if(boost::iequals(tag, "support") && boost::iequals(val, "gnutella2"))
						g2support = true;
					else if(boost::iequals(tag, "access") && boost::iequals(val, "period"))
						s >> period;
				}
				break;
			}
			case 'H': case 'h':
			{
				std::string address;
				std::time_t seen = 0;
				if(s >> address)
				{
					s >> seen;
					seen = seen <= System::Now() ? seen : System::Now();
					ip::Endpoint ep;
					if(ep.FromString(address))
						hubs[ep] = System::Since(seen);

				}
				break;
			}
			case 'U': case 'u':
			{
				std::string address;
				uint seen = 0;
				if(s >> address)
				{
					s >> seen;
					webcaches[address] =  System::Now() - seen;
				}
			}
		}
	}

	if(g2support)
	{
		System::LogBas() << "Discovered " << hubs.size() << " hub(s) and " << webcaches.size() << " web cache(s)" << std::endl;
		for(Endpoints::iterator i = hubs.begin(); i != hubs.end(); ++i)
			System::GetHubCache()->Add(i->first, i->second);
		for(WebCaches::iterator i = webcaches.begin(); i != webcaches.end(); ++i)
			AddCache(i->first);
		if(!hubs.empty())
			System::GetHubCache()->Save();
	}
	else
		caches_[address_].banned = true;
}	

void Discovery::LoadDefaults()
{
	System::LogAdv() << "Loading default webcaches" << std::endl;

	caches_.clear();

	AddCache("http://gwc.dyndns.info:28960/gwc.php");
	AddCache("http://gwc.frodoslair.net/skulls/skulls");
	AddCache("http://karma.cloud.bishopston.net:33559/");
	AddCache("http://guufshop.com/skulls/skulls.php");
	AddCache("http://grantgalitz.com/Beacon/gwc.php");
	AddCache("http://cache.pongwar.com/");
	AddCache("http://cache2.bazookanetworks.com/g2/bazooka.php");
	AddCache("http://cache.trillinux.org/g2/bazooka.php");
	AddCache("http://dkac.trillinux.org/dkac/dkac.php");
	AddCache("http://gwc2.wodi.org/skulls.php");
	AddCache("http://skulls.jimmysjunk.co.uk/skulls.php");
	AddCache("http://silvers.zyns.com/Beacon/gwc.php"); //home, sweet home =)
	AddCache("http://gwc.lame.net/gwcii.php");
	AddCache("http://gwc.cluephone.com/skulls.php");
	AddCache("http://gwebcache.ns1.net/");
	AddCache("http://cache.wru.pl/skulls.php");
	AddCache("http://jayl.de/gweb/g2/bazooka.php");
	AddCache("http://dogma.cloud.bishopston.net:33559/");
	AddCache("http://aniraws.com/bootstrap/skulls.php");
	AddCache("http://midian.jayl.de/g2/bazooka.php");
	AddCache("http://gwc.gofoxy.net:2108/gwc/cgi-bin/fc");
	AddCache("http://gweb2.4octets.co.uk/gwc.php");
	AddCache("http://hub.dynoisp.com/skulls/skulls.php");
	AddCache("http://gwc.acidjunkie.co.cc/skulls.php");
	AddCache("http://www.gofoxy.net/gwc/cgi-bin/fc");
	AddCache("http://gwc.iblinx.com:2108/gwc/cgi-bin/fc");	
}

void Discovery::Load()
{
	
	std::ifstream f((System::GetSettings()->general.appHome + "/discovery.dat").c_str());
	std::string line;
	int goodCount = 0;
	while(std::getline(f, line))
	{
		if(line.empty() || line[0] == '#') 
			continue;
		
		char prefix;
		WebCache gwc;
		std::stringstream s(line);

		if(s >> prefix >> gwc.address)
		{
			if(!(s >> gwc.timestamp) && prefix == 'A')
				gwc.timestamp = time(0);
			else if(prefix == 'B' || prefix == 'X')
				gwc.banned = true;
			if(!gwc.banned)
				++goodCount;
			caches_[gwc.address] = gwc;
		}
	}
	if(goodCount == 0)
	{
		caches_.clear();
		LoadDefaults();
	}
}

void Discovery::AddCache(const std::string& address)
{
	url::Locator locator;
	if(locator.FromString(address))
	{
		WebCache gwc;
		gwc.address = address;
		AddCache(gwc);
	}
}

void Discovery::AddCache(const Discovery::WebCache& gwc)
{
	Caches::iterator i = caches_.find(gwc.address);
	if(i != caches_.end() && i->second.banned) 
		return;
	caches_[gwc.address] = gwc;
}

void Discovery::Save()
{
	std::ofstream f((System::GetSettings()->general.appHome + "/discovery.dat").c_str());
	f << "#Web caches. To add a cache use A prefix followed by space and cache address. For example:" << std::endl;
	f << "#A http://some_site/gwc.php" << std::endl;
	f << "#Third parameter is a timestamp. Don't change it manually." << std::endl;
	f << "#Legend: (A)live, (B)anned, (U)ntested." << std::endl;
	const time_t too_old = 60 * 60 * 24 * 7;
	for(Caches::iterator i = caches_.begin(); i != caches_.end(); ++i)
	{
		WebCache gwc = i->second;
		
		if(gwc.banned)
			f << "B ";
		else if(time(0) - gwc.timestamp  > too_old)
			f << "U ";
		else 
			f<< "A ";
		
		f << gwc.address << " ";
		f << gwc.timestamp << std::endl;
	}
}
