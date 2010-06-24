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
#include "g2net.hpp"
#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include <fstream>
#include "verbose.hpp"
#include "url.hpp"
#include <vector>
#include "ip.hpp"
#include <assert.h>
#include "settings.hpp"
#include "system.hpp"

typedef std::vector<std::string> StringVector;

Discovery::Discovery():
	socket_(System::GetIo()), 
	resolver_(System::GetIo()), 
	active_(true), 
	response_(RESPONSE_MAX_SIZE)
{
	Load();
	StringVector goodCaches;
	for(Caches::iterator i = caches_.begin(); i != caches_.end(); ++i)
		if(!i->second.banned) goodCaches.push_back(i->second.address);
	assert(!goodCaches.empty());

	address_ = goodCaches[rand() % goodCaches.size()];
			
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

		verb.bas << "Discovery started for: " << locator.Format() << verb.flush;
		ba::ip::tcp::resolver::query query(locator.host, boost::lexical_cast<std::string>(locator.port));
		resolver_.async_resolve(query, boost::bind(&Discovery::OnResolved, this, ba::placeholders::error, ba::placeholders::iterator));
	}
	else
	{
		caches_[address_].banned = true;
		Stop();
	}
}

bool Discovery::Active()
{
	return active_;
}

void Discovery::Stop()
{
	Save();
	active_ = false;
}

void Discovery::OnResolved(const bs::error_code& err, ba::ip::tcp::resolver::iterator iEndpoint)
{
	if(err)
	{
		caches_.erase(address_);
		Stop();
	}
	else
	{
		ba::ip::tcp::endpoint endpoint = *iEndpoint;
		socket_.async_connect(endpoint, boost::bind(&Discovery::OnConnected, this, ba::placeholders::error, ++iEndpoint));
	}
}

void Discovery::OnConnected(const bs::error_code& err, ba::ip::tcp::resolver::iterator iEndpoint)
{
	if(!err)
	{

		ba::async_write(socket_, request_, boost::bind(&Discovery::OnWrite, this, ba::placeholders::error));
	}
	else if(iEndpoint != ba::ip::tcp::resolver::iterator())
	{
		socket_.close();
		ba::ip::tcp::endpoint endpoint = *iEndpoint;
		socket_.async_connect(endpoint, boost::bind(&Discovery::OnConnected, this, ba::placeholders::error, ++iEndpoint));
	}
	else
	{
		caches_.erase(address_);
		Stop();
	}
}

void Discovery::OnWrite(const bs::error_code& err)
{
	if(!err)
		ba::async_read_until(socket_, response_, "\r\n\r\n", boost::bind(&Discovery::OnHeader, this, ba::placeholders::error));
	else
	{
		caches_[address_].banned = true;
		Stop();
	}
}

void Discovery::OnHeader(const bs::error_code& err)
{
	if(!err)
	{
		std::istream r(&response_);
		std::string ver;
		int code;
		if((r >> ver >> code) && code == 200)
		{
			response_.consume(response_.size());
			ba::async_read(socket_, response_, ba::transfer_at_least(1), boost::bind(&Discovery::OnFile, this, ba::placeholders::error)); 
			return;
		}
	}
	caches_.erase(address_);
	Stop();
}

void Discovery::OnFile(const bs::error_code& err)
{
	if(!err)
		ba::async_read(socket_, response_, ba::transfer_at_least(1), boost::bind(&Discovery::OnFile, this, ba::placeholders::error));
	else if(err == boost::asio::error::eof)
	{
		OnFileReceived();
		Stop();
	}
	else
	{
		caches_.erase(address_);
		Stop();
	}
}

void Discovery::OnFileReceived()
{
	typedef std::map<ip::Endpoint, uint> Endpoints;
	typedef std::map<std::string, uint> WebCaches;
	Endpoints hubs;
	WebCaches webcaches;
	std::istream responseStream(&response_);
	std::string line;
	bool g2support = false;
	uint32 period = 0;
	while(std::getline(responseStream, line))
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
					webcaches[address] =  time(0) - seen;
				}
			}
		}
	}

	if(g2support)
	{
		verb.adv << "Discovered " << hubs.size() << " hub(s) and " << webcaches.size() << " web cache(s)" << verb.flush;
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
	verb.adv << "Loading default webcaches" << verb.flush;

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
		GWebCache gwc;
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
		GWebCache gwc;
		gwc.address = address;
		AddCache(gwc);
	}
}

void Discovery::AddCache(const Discovery::GWebCache& gwc)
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
		GWebCache gwc = i->second;
		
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
