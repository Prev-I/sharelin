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

#include "keykeeper.hpp"
#include <assert.h>
#include "time.hpp"

std::size_t KeyKeeper::Size() const
{
	assert(cache_.size() == hubs_.size());
	return cache_.size();
}

bool KeyKeeper::Has(Net::IpAddress ip) const
{
	return cache_.find(ip) != cache_.end();
}

void KeyKeeper::Move()
{
	if(hubs_.empty()) return;

	hubs_.push_back(hubs_.front());
	hubs_.pop_front();

	const std::time_t expired = 60 * 60;
	while(!hubs_.empty() && Time::Since(hubs_.front().timestamp) > expired)
			Remove(hubs_.front().endpoint.ip);
}

void KeyKeeper::Remove(Net::IpAddress ip)
{
	for(HubsType::iterator i = hubs_.begin(); i != hubs_.end(); ++i)
		if(i->endpoint.ip == ip)
		{
			hubs_.erase(i);
			break;
		}
	cache_.erase(ip);
}

HubWithKey& KeyKeeper::Top()
{
	if(hubs_.empty()) throw Error("No hubs");
	return hubs_.front();
}

void KeyKeeper::AddKey(Net::Endpoint endpoint, Net::Endpoint returnEndpoint, uint32 key)
{
	if(!Has(endpoint.ip))
	{
		HubWithKey hub;
		hub.timestamp = Time::Now();
		hub.key = key;
		hub.endpoint = endpoint;
		hub.returnEndpoint = returnEndpoint;
		hubs_.push_back(hub);
		cache_.insert(endpoint.ip);
	}
}

