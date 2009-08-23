/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Andrey Stroganov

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

#include "dnsresolver.h"
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include "debug.h"


DnsResolver::Result DnsResolver::Resolve(const std::string& name)
{
	const std::size_t maxNameSize = 50;
	if(name.size() > maxNameSize)
		return Result(true, INVALID_IP);

	Result res(false, INVALID_IP);
	MLock lock(mx_);
	NameIpTable::iterator i = resolvedNames_.find(name);
	if(i != resolvedNames_.end())
		res = Result(true, i->second);
	
	pendingNames_.insert(name);

	return res;
}

void DnsResolver::Run()
{
	const unsigned int delay = 1000;
	const std::size_t maxNames = 10000;
	for(;;)
	{
		usleep(delay);

		std::string name;
		mx_.Lock();
		if(pendingNames_.empty())
		{
			mx_.Unlock();
			continue;
		}
		else
		{
			name = *pendingNames_.begin();
			pendingNames_.erase(pendingNames_.begin());
		}
		mx_.Unlock();

		uint32 ip = inet_addr(name.c_str());
		if(ip == INADDR_NONE)
		{
			hostent* h;
			h = gethostbyname(name.c_str());
			if(h != NULL) 
				ip = ((in_addr *)h->h_addr)->s_addr;
		}

		if(ip == INADDR_NONE)
			ip = INVALID_IP;

		MLock lock(mx_);
		resolvedNames_[name] = ip;

		if(pendingNames_.size() > maxNames)
			pendingNames_.clear();

		if(resolvedNames_.size() > maxNames)
			resolvedNames_.clear();
	}
}
