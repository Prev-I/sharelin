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

#include "misc.h"
#include <fstream>
#include "hubcache.h"
#include "g2node.h"
#include "settings.h"
#include "netmanager.h"
#include "verbose.h"
#include "discovery.h"
extern Settings settings;
extern NodeInfo local_node_info;
extern Discovery discovery;

bool HubCache::Save()
{
	MLock lock(mx_);
	std::ofstream f("hubs.dat");
	if(!f) return false;

	f << "#Sharelin's hub cache." << std::endl;
	f << "#To add hub manually just type it's address and port. Don't add timestamp." << std::endl;
	for(HubSet::iterator i = cache_.begin(); i != cache_.end(); i++)
		f << AddrToStr(i->address) << " " << i->timestamp << "\n";
	f.close();

	return true;
}

bool HubCache::Start()
{
	std::ifstream f("hubs.dat");
	if(!f.good())
		return false;

	std::string line;
	while(std::getline(f, line))
	{
		if(line.empty() || line[0] == '#')
			continue;

		std::stringstream s(line);
		std::string address;
		uint32 ts = 0;
		s >> address >> ts;	
		Add(address4(address), ts);
	}
	f.close();

	verb.bas << "Hub cache has " << ToString(cache_.size()) << " addressed." << verb.flush;

	return true;
}

HubCache::HubCache()
{
	period_save_.Set(2 * 60 * 1000); // 2 minutes
}

void HubCache::Add(const address4& addr, uint32 ts)
{
	HubInfo hi;
	hi.address = addr;
	hi.timestamp = ts;
	Add(hi);
}

void HubCache::Tic()
{
	if(period_save_.Set())
		Save();
	
	MLock lock(mx_);

	const size_t few_hubs = 50;
	if(cache_.size() < few_hubs)
		discovery.Gather();
	
	const size_t max_hubs = 3000;
	while(cache_.size() > max_hubs)
		cache_.get<hub_timestamp>().erase(cache_.get<hub_timestamp>().rbegin()->timestamp);
}

void HubCache::Add(const HubInfo& info) 
{
	MLock lock(mx_);
	cache_.insert(info);
}

void HubCache::Remove(const address4& addr)
{
	MLock lock(mx_);
	verb.dev << "Removing address: " << AddrToStr(addr) << verb.flush;
	cache_.get<hub_address>().erase(addr);
}

