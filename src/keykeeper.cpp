/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010 Andrey Stroganov <savthe@gmail.com>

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
#include "system.hpp"
#include "g2packet.hpp"
#include "hubcache.hpp"
#include "g2net.hpp"
#include <stdexcept>
#include "foreach.hpp"

namespace {
const uint NEED_KEYS = 15;
const std::time_t QUERY_TIMEOUT = 15;
}

namespace Search {

KeyKeeper::KeyKeeper():
	needKeys_(0),
	periodQuery_(Time::Milliseconds(500))
{
}

void KeyKeeper::NeedMoreHubs()
{
	needKeys_ = NEED_KEYS;
}

void KeyKeeper::OnTimer()
{
	if(srchHubs_.empty()) NeedMoreHubs();
	if(periodQuery_.Set()) 
	{
		UpdatePendingQueue();
		DoQuery();
	}
}

void KeyKeeper::OnQKA(const g2::Packet& qka, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	//std::cout << "GOT QKA from " << endpoint.ToString() << " need: " << requestKeys_ << std::endl;
	if(needKeys_ == 0) return;

	uint32 qkey = 0;
	ip::Endpoint proxy;
	ip::Endpoint remote;

	if(proto == ip::protocol::UDP)
	{	
		remote = endpoint;
		proxy = System::GetEndpoint();
	}
	else proxy = endpoint;

	g2::Reader r(qka);
	while(r.Next())
	{
		switch(r.Type())
		{
			case g2::QK: qkey = r.Follow().Pod<uint32>(); break;
			case g2::SNA: 
			{
				ip::Address addr;
				addr.value = r.Pod<uint32>();
				//std::cout << "SNA: " << addr << std::endl;
				break;
			}
			case g2::QNA: 
			{
				remote.address.value = r.Pod<uint32>();
				if(r.BytesLeft() == 6)
					remote.port = r.Pod<uint16>(4);
			}
		}
	}

	if(qkey == 0) return;
	
	G2::HubInfo hub = System::GetHubCache()->Find(remote.address);
	if(hub.Empty())
	{
		hub.endpoint = remote;
		hub.proxy = proxy;
	}

	hub.Touch();
	hub.QueryKey(qkey);

	System::GetHubCache()->Update(hub);

	System::LogBas() << "Got query key for " << hub.endpoint << " Issued for " << hub.proxy << std::endl;

	--needKeys_;
}

void KeyKeeper::TryAfter(ip::Address addr, uint sec)
{
	SearchableHubs::iterator i = srchHubs_.find(addr);
	if(i != srchHubs_.end())
		i->second.after = System::Now() + sec;
}

void KeyKeeper::DoQuery()
{
	if(needKeys_ == 0) return;

	G2::HubInfo hub = System::GetHubCache()->GetHubWithoutKey();
	if(hub.Empty()) return;

	hub.tsKey = System::Now();
	System::GetHubCache()->Update(hub);

	if(System::GetNetwork()->IsConnected(hub.endpoint)) return;

	QueryHub(hub);
}

void KeyKeeper::QueryHub(G2::SearchableHub hub)
{
	hub.after = System::Now() + QUERY_TIMEOUT;

	g2::Packet qkr;
	g2::Writer w(qkr);

	if(System::Firewalled())
	{
		hub.returnEndpoint = System::GetNetwork()->RandomHub();
		if(hub.returnEndpoint.Empty()) return;

		w.Begin(g2::QKR);
		w.Begin(g2::QNA);
		w.Pod(hub.endpoint.address.value);
		w.Pod(hub.endpoint.port);
		w.Close(g2::QNA);
		w.Close(g2::QKR);
		System::GetNetwork()->Send(qkr, hub.returnEndpoint, ip::protocol::TCP);
	}
	else
	{
		hub.returnEndpoint = System::GetNetwork()->GetEndpoint();
		assert(!hub.returnEndpoint.Empty());

		w.Begin(g2::QKR);
		w.Begin(g2::RNA);
		w.Pod(hub.returnEndpoint.address.value);
		w.Pod(hub.returnEndpoint.port);
		w.Close(g2::RNA);
		w.Close(g2::QKR);
		System::GetNetwork()->Send(qkr, hub.endpoint, ip::protocol::UDP);
	}
}

} //namespace Search

