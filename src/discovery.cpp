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

#include "discovery.h"
#include "dnsresolver.h"
#include "asyncsocket.h"
#include "identity.hpp"
#include "hubcache.h"
#include <netinet/in.h>
#include <arpa/inet.h>
#include <boost/algorithm/string.hpp>
#include "misc.h"
#include <fstream>
#include "verbose.h"

extern HubCache hub_cache;
extern DnsResolver dns_resolver;
extern Verbose verb;

class GwcRequest: protected AsyncSocket, protected DnsClient
{
	friend class Discovery;
public:
	enum StatusType{ACTIVE, ERROR, SUCCESS};
	
	GwcRequest(const URL& u, Discovery* discovery);
	URL url;
	StatusType status;
	void Tic();
protected:
	void OnConnect();
	void OnClose(int err);
	void OnReceive();
	void OnResolved(uint32 ip);
	void OnFailed();
private:
	StatusType HandleData(const StrVector& lines);
	std::string buffer_;
	Discovery* discovery_;
	time_t connect_time;
};

void GwcRequest::Tic()
{
	const time_t expire = 10;
	if(connect_time && Since(connect_time) > expire)
	{
		Close();
		status = ERROR;
	}
}

void GwcRequest::OnResolved(uint32 ip)
{
	Connect(ip, url.port);
}

void GwcRequest::OnFailed()
{
	status = ERROR;
}

GwcRequest::GwcRequest(const URL& u, Discovery* discovery):
	url(u), status(ACTIVE), discovery_(discovery), connect_time(0)
{
	uint32 ip = inet_addr(url.host.c_str());
	if(ip == INADDR_NONE)
		dns_resolver.Resolve(url.host, this);
	else
		Connect(ip, url.port);
}

void GwcRequest::OnConnect()
{
	std::stringstream header;
	header << "GET " << url.FormatQuery() << " HTTP/1.0\r\n";
	header << "Host: " << url.host << "\r\n";
	header << "User-Agent: " << MY_FULL_NAME << "\r\n";
	header << "Coneection: close\r\n";
	header << "\r\n";
	SendString(header.str());
	connect_time = time(0);
}

void GwcRequest::OnReceive()
{
	const int buf_size = 1024;
	const size_t max_buffer_size = 32 * 1024;
	char buf[buf_size];
	int n = Receive(buf, buf_size);
	if(n <= 0)
		status = ERROR;
	else
	{
		buffer_ += std::string(buf, n);
		if(buffer_.size() >= max_buffer_size)
		{
			Close();
			status = ERROR;
		}
	}
}

GwcRequest::StatusType GwcRequest::HandleData(const StrVector& lines)
{
	bool g2support = false;
	uint32 period = 0;
	for(StrVector::const_iterator i = lines.begin(); i != lines.end(); ++i)
	{
		StrVector parts;
		boost::split(parts, *i, boost::is_any_of("|"));
		if(parts.size() > 2 && (parts[0] == "I" || parts[0] == "i"))
		{
			const std::string param = ToLower(parts[1]);
			g2support = g2support || (param == "support" && ToLower(parts[2]) == "gnutella2");
			if(param == "access" && parts.size() >= 4)
				if(sscanf(parts[3].c_str(), "%u", &period) != 1)
					period = 0;
		}
	}
	if(!g2support)
		return ERROR;
	
	for(StrVector::const_iterator i = lines.begin(); i != lines.end(); ++i)
	{
		StrVector parts;
		boost::split(parts, *i, boost::is_any_of("|"));
		if(parts[0].empty() || parts.size() < 3)
			continue;
		switch(parts[0][0])
		{
			case 'H': case 'h':
			{
				StrVector addr_parts;
				boost::split(addr_parts, parts[1], boost::is_any_of(":"));
				if(addr_parts.size() != 2 || !IsIP(addr_parts[0].c_str()) || !IsUInt(addr_parts[1])) break;
				hub_cache.Add(address4(parts[1]), time(0));
			}
			break;
			case 'U': case 'u':
				discovery_->AddCache(parts[1]);
				break;
		}
	}
	
	return SUCCESS;
}

void GwcRequest::OnClose(int err)
{
	if(err)
	{
		status = ERROR;
		return;
	}
	
	typedef std::string::size_type StrPos;
	const StrPos npos = std::string::npos;
	StrPos header_end = buffer_.find("\r\n\r\n");
	if(header_end == npos || header_end < 20 || buffer_.compare(9, 3, "200"))
	{
		status = ERROR;
		return;
	}
		
	std::string data = buffer_.substr(header_end + 2);
	boost::replace_all(data, "\r\n", "\n");
	boost::replace_all(data, "\r", "\n");
	
	StrVector lines;
	boost::split(lines, data, boost::is_any_of("\n"));
	status = HandleData(lines);
}

void Discovery::Gather()
{
	const size_t min_caches = 5;
	const size_t max_requests = 10;
	
	mx_.Lock();
	if(!requests_.empty()) 
	{
		mx_.Unlock();
		return;
	}
	const size_t caches_size = caches_.size();
	mx_.Unlock();
	
	verb.adv << "Gathering caches" << verb.flush;
	
	if(caches_size < min_caches) LoadDefaults();
	
	MLock lock(mx_);
	StrVector cv;
	for(CacheList::iterator i = caches_.begin(); i != caches_.end(); ++i)
		if(!i->second.banned) cv.push_back(i->second.address);
			
	while(requests_.size() < max_requests && !cv.empty())
	{
		const size_t i = rand() % cv.size();
		URL url;
		if(url.FromString(cv[i]))
		{
			if(url.port == 0) 
				url.port = 80;
			
			url.query = "net=gnutella2&support=1&get=1&client=" + MY_VENDOR_STRING + MY_VERSION;
			requests_.push_back(new GwcRequest(url, this));
			verb.adv << "Querying: " << url.Get() << verb.flush;
		}
		else
			caches_[cv[i]].banned = true;
		cv.erase(cv.begin() + i);
	}
}

void Discovery::Tic()
{
	MLock lock(mx_);
	bool active = !requests_.empty();
	for(RequestList::iterator i = requests_.begin(); i != requests_.end();)
	{
		URL url = (*i)->url;
		if(url.port == 80) 
			url.port = 0;
		url.query.clear();
		const std::string cache = url.Get();
		switch((*i)->status)
		{
			case GwcRequest::ACTIVE: 
				(*i)->Tic();
				++i; 
				break;
			case GwcRequest::ERROR:
				caches_[cache].banned = true;
				caches_[cache].querried = time(0);
				delete *i;
				i = requests_.erase(i);
				break;
			case GwcRequest::SUCCESS:
				caches_[cache].querried = time(0);
				delete *i;
				i = requests_.erase(i);
				break;
		}
	}
	
	if(active && requests_.empty())
		Save();
}

void Discovery::LoadDefaults()
{
	verb.adv << "Loading default webcaches" << verb.flush;

	AddCache("http://gwc.dyndns.info:28960/gwc.php");
	AddCache("http://www.valkyrie.net/~geek/gnucache/skulls.php");
	AddCache("http://reukiodo.dyndns.org/beacon/gwc.php");
	AddCache("http://gwc.frodoslair.net/skulls/skulls");
	AddCache("http://karma.cloud.bishopston.net:33559/");
	AddCache("http://guufshop.com/skulls/skulls.php");
	AddCache("http://gwc.mitigated.net/gwc.php");
	AddCache("http://grantgalitz.com/Beacon/gwc.php");
	AddCache("http://cache.pongwar.com/");
	AddCache("http://cache2.bazookanetworks.com/g2/bazooka.php");
	AddCache("http://cache.trillinux.org/g2/bazooka.php");
	AddCache("http://dkac.trillinux.org/dkac/dkac.php");
	AddCache("http://gwc2.wodi.org/skulls.php");
	AddCache("http://skulls.jimmysjunk.co.uk/skulls.php");
	AddCache("http://silvers.servehttp.com/Beacon/gwc.php"); //home, sweet home =)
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

void Discovery::Start()
{
	verb.adv << "Loading webcaches" << verb.flush;
	std::ifstream f("discovery.dat");
	std::string line;
	while(std::getline(f, line))
	{
		if(line.empty() || line[0] == '#') 
			continue;
		
		StrVector parts;
		boost::split(parts, line, boost::is_any_of(" "));
		if(parts.size() < 2 || parts[0].empty() || parts[1].empty()) 
			continue;
		
		GWebCache gwc;
		gwc.address = parts[1];		
		
		uint32 ts = 0;
		if(parts.size() >= 3) ts = atoi(parts[2].c_str());
		
		if(parts[0] == "U") 
			ts = 0;
		else if(parts[0] == "A" && ts == 0) 
			ts = time(0);
		else if(parts[0] == "B" || parts[0] == "X") 
			gwc.banned = true;
		else 
			continue;
		
		caches_[parts[1]] = gwc;
	}
}

void Discovery::AddCache(const std::string& address)
{
	URL url;
	if(url.FromString(address))
	{
		GWebCache gwc;
		gwc.address = address;
		AddCache(gwc);
	}
	else
		std::cout << "Bad address: " << address << std::endl;
}

void Discovery::AddCache(const GWebCache& gwc)
{
	MLock lock(mx_);
	CacheList::iterator i = caches_.find(gwc.address);
	if(i != caches_.end() && i->second.banned) 
		return;
	caches_[gwc.address] = gwc;
}

void Discovery::Save()
{
	verb.adv << "Saving webcaches" << verb.flush;
	std::ofstream f("discovery.dat");
	f << "#Web caches. To add a cache use A prefix followed by space and cache address. For example:" << std::endl;
	f << "#A http://some_site/gwc.php" << std::endl;
	f << "#Third parameter is a timestamp. Don't change it manually." << std::endl;
	f << "#Legend: (A)live, (B)anned, (U)ntested." << std::endl;
	const time_t too_old = 60 * 60 * 24 * 7;
	for(CacheList::iterator i = caches_.begin(); i != caches_.end(); ++i)
	{
		GWebCache gwc = i->second;
		
		if(gwc.banned)
			f << "B ";
		else if(Since(gwc.querried) > too_old)
			f << "U ";
		else 
			f<< "A ";
		
		f << gwc.address << " ";
		f << gwc.querried << std::endl;
	}
}
