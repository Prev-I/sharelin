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
#include <sys/socket.h>


void DnsResolver::Resolve(const std::string& name, DnsClient* client)
{
	MLock lock(mx_);
	clients_[client] = name;
}

/*void DnsResolver::Detach(DnsClient* client)
{
	MLock lock(mx_);
	clients_.erase(client);
	client_->status_ = DnsClient::IDLE;
}*/

void DnsResolver::Run()
{
	const unsigned int delay = 1000;
	for(;;)
	{
		usleep(delay);
		DnsClient* client = 0;
		std::string name;
		mx_.Lock();
		if(!clients_.empty())
		{
			client = clients_.begin()->first;
			name = clients_.begin()->second;
		}
		mx_.Unlock();
		if(client)
		{
			uint32 ip = inet_addr(name.c_str());
			if(ip == INADDR_NONE)
			{
				hostent* h;
				h = gethostbyname(name.c_str());
				if(h != NULL) 
					ip = ((in_addr *)h->h_addr)->s_addr;
			}

			MLock lock(mx_);
			if(clients_.find(client) != clients_.end())
			{
				clients_.erase(client);
				if(ip)
					client->OnResolved(ip);
				else
					client->OnFailed();
			}
		}
	}
}
