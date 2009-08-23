/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov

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

#include "dlsources.h"
#include "debug.h"

bool DownloadSources::Suggest(SourceHost& host)
{
	MLock lock(mx_);
	for(HostCache::iterator i = cache_.begin(); i != cache_.end(); ++i)
	{
		SourceHost& h = i->second;
		if(h.tryAfter < time(0) && h.connections < h.maxConnections)
		{
			h.connections++;
			host = h;
			return true;
		}
	}

	return false;
}

uint DownloadSources::Size() 
{
	MLock lock(mx_);
	return cache_.size();
}

void DownloadSources::Add(const SourceHost& host)
{
	MLock lock(mx_);
	BannedHosts::iterator i = banned_.find(host.address);
	if(i != banned_.end())
	{
		if(i->second < time(0))
			banned_.erase(i);
		else
			return;
	}

	if(cache_.find(host.address) == cache_.end())
	{
		cache_[host.address] = host;
		guids_[host.guid] = host.address;
	}
}

void DownloadSources::SetMaxConnections(address4 address, uint maxConnections)
{
	MLock lock(mx_);
	HostCache::iterator i = cache_.find(address);
	if(i != cache_.end())
		i->second.maxConnections = maxConnections;
}

void DownloadSources::OnDisconnected(address4 address, HostStatus status)
{
	const time_t waitTimeout = 10 * 60;
	const uint maxFailures = 3;

	MLock lock(mx_);
	HostCache::iterator i = cache_.find(address);
	if(i == cache_.end())
		return;
	i->second.connections--;
	switch(status)
	{
		case GOOD:
			break;
		case BADHOST:
			i->second.failures = maxFailures;
			break;
		case WAIT:
			i->second.failures++;
			i->second.tryAfter = time(0) + waitTimeout; 
			break;
	}

	if(i->second.failures == maxFailures)
	{
		const time_t banTime = 60 * 60; 
		guids_.erase(i->second.guid);
		cache_.erase(i);
		banned_[address] = time(0) + banTime;
	}
}

SourceHost DownloadSources::GetHost(address4 address)
{
	MLock lock(mx_);
	SourceHost host;
	HostCache::iterator i = cache_.find(address);
	if(i != cache_.end())
		host = i->second;
	return host;
}

SourceHost DownloadSources::GetHost(const GUID& guid)
{
	MLock lock(mx_);
	GuidsTable::iterator i = guids_.find(guid);
	if(i != guids_.end())
	{
		ASSERT(cache_.find(i->second) != cache_.end());
		return cache_[i->second];
	}
	return SourceHost();
}

void DownloadSources::AddConnection(address4 address)
{
	MLock lock(mx_);
	HostCache::iterator i = cache_.find(address);
	if(i != cache_.end())
		i->second.connections++;
}
