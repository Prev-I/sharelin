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
#include "misc.hpp"
#include <sstream>

const std::string hubsFile = "hubs.dat";

bool HubCache::Save()
{
	std::ofstream f(hubsFile.c_str());
	if(!f.good()) return false; 

	f << "#Sharelin's hub cache." << std::endl;
	f << "#To add hub manually just type it's address and port. Don't add timestamp." << std::endl;
	for(HubSet::iterator i = cache_.begin(); i != cache_.end(); i++)
		f << EndpointToString(i->endpoint) << " " << i->timestamp << "\n";
	return true;
}

bool HubCache::Load()
{
	std::ifstream f(hubsFile.c_str());
	if(!f.good()) return false;

	std::string line;
	while(std::getline(f, line))
	{
		if(line.empty() || line[0] == '#')
			continue;

		std::stringstream s(line);
		std::string endpoint;
		uint32 ts = 0;
		s >> endpoint >> ts;	
		try
		{
			Add(StringToEndpoint(endpoint), ts);
		}
		catch(std::runtime_error&) { }
	}
	f.close();
	return true;
}

void HubCache::Add(EndpointV4 endpoint, uint32 ts)
{
	HubInfo hi;
	hi.endpoint = endpoint;
	hi.timestamp = ts;
	Add(hi);
}

std::size_t HubCache::Size() const
{
	return cache_.size();
}

void HubCache::Add(const HubInfo& info) 
{
	cache_.insert(info);
	const size_t max_hubs = 3000;
	if(cache_.size() > max_hubs)
		cache_.get<key_timestamp>().erase(cache_.get<key_timestamp>().rbegin()->timestamp);
}

void HubCache::Remove(EndpointV4 endpoint)
{
	cache_.get<key_endpoint>().erase(endpoint);
}

