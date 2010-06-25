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

#include <fstream>
#include "hubcache.hpp"
#include <stdexcept>
#include <string>
#include <sstream>
#include "system.hpp"

HubCache::HubCache():
	periodSave_(Time::Minutes(5), Time::LONG_WAIT)
{
}

void HubCache::OnTimer()
{
	if(periodSave_.Set())
		Save();
}

bool HubCache::Save()
{
	std::ofstream f(hubsFile_.c_str());
	if(!f.good()) 
	{
		System::LogBas() << "Hub cache couldn't open file: " << hubsFile_ << std::endl;
		return false; 
	}

	f << "#Sharelin's hub cache." << std::endl;
	f << "#To add hub manually just type it's address and port. Don't add timestamp." << std::endl;
	for(HubSet::iterator i = cache_.begin(); i != cache_.end(); i++)
		f << i->endpoint.ToString() << " " << i->timestamp << "\n";
	return true;
}

bool HubCache::Start(const std::string& fname)
{
	hubsFile_ = fname;
	std::ifstream f(hubsFile_.c_str());
	if(f.good()) 
	{
		System::LogBas() << "Hub cache couldn't open file: " << hubsFile_ << std::endl;
		return false;
	}

	std::string line;
	while(std::getline(f, line))
	{
		if(line.empty() || line[0] == '#')
			continue;

		std::stringstream s(line);
		std::string strEndpoint;
		uint32 ts = 0;
		s >> strEndpoint >> ts;	
		ip::Endpoint ep;
		if(ep.FromString(strEndpoint))
			Add(ep, ts);
	}
	f.close();

	return true;
}

void HubCache::Add(ip::Endpoint ep, uint32 ts)
{
	G2::HubInfo hi;
	hi.endpoint = ep;
	hi.timestamp = ts;
	Add(hi);
}

std::size_t HubCache::Size() const
{
	return cache_.size();
}

void HubCache::Add(const G2::HubInfo& info) 
{
	cache_.insert(info);
	const size_t max_hubs = 3000;
	if(cache_.size() > max_hubs)
		cache_.get<key_timestamp>().erase(cache_.get<key_timestamp>().rbegin()->timestamp);
}

void HubCache::Remove(ip::Endpoint endpoint)
{
	Remove(endpoint.address);
}

void HubCache::Remove(ip::Address addr)
{
	cache_.get<key_endpoint>().erase(ip::Endpoint(addr));
}

ip::Endpoint HubCache::RandomEndpoint() const
{
	if(cache_.empty()) throw NotFound();

	std::size_t n = rand() % cache_.size();
	HubSet::const_iterator i; 
	for(i = cache_.begin(); i != cache_.end() && n; ++i, --n);

	return i->endpoint;
}

G2::HubInfo HubCache::Find(ip::Address addr) const
{
	HubSet::index_const_iterator<key_endpoint>::type i;
	i = cache_.get<key_endpoint>().find(addr);
	if(i == cache_.get<key_endpoint>().end()) throw NotFound();
	return *i;
}

