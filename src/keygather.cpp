/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#include "keygather.hpp"

Net::Endpoint KeyGather::Retrieve(Net::IpAddress ip)
{
	Cache::iterator i = cache_.find(ip);
	if(i == cache_.end()) throw Error("No hub");
	Net::Endpoint ep = i->second;
	cache_.erase(i);
	return ep;
}

void KeyGather::Add(Net::Endpoint ep)
{
	if(cache_.find(ep.ip) == cache_.end())
		hubs_.push_back(ep);
}

Net::Endpoint KeyGather::GetToQuery()
{
	while(!hubs_.empty() && cache_.find(hubs_.front().ip) != cache_.end())
		hubs_.pop_front();

	if(hubs_.empty()) throw Error("No hubs");

	Net::Endpoint ep = hubs_.front();
	cache_[ep.ip] = ep;
	hubs_.pop_front();
	return ep;
}

void KeyGather::Clear()
{
	cache_.clear();
	hubs_.clear();
}

std::size_t KeyGather::CountHubs() const
{
	return hubs_.size();
}	

