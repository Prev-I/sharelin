/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011 Andrey Stroganov <savthe@gmail.com>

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
#include "neighbors.hpp"
#include "../app.hpp"
#include "../g2packet.hpp"
#include "../verb.hpp"
#include "../g2net.hpp"
#include "util.hpp"
#include "tools.hpp"
#include "keykeeper.hpp"

namespace srch {

KeyGather::KeyGather(KeyKeeper* kk):
	pKeeper_(kk),
	periodPurge_(boost::posix_time::seconds(1)),
	needKeys_(20)
{
}

void KeyGather::debug() const
{
}

void KeyGather::onQKA(const G2::Packet& qka, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	//std::cout << "GOT QKA from " << endpoint << " need: " << requestKeys_ << std::endl;
	QueryKey qkey = 0;
	ip::Endpoint proxy;
	ip::Endpoint remote;

	if(proto == ip::protocol::UDP)
	{	
		remote = endpoint;
		proxy = app::endpoint();
	}
	else proxy = endpoint;

	G2::Reader r(qka);
	while(r.Next())
	{
		switch(r.Type())
		{
			case G2::QK: qkey = r.Child().Pod<uint32>(); break;
			case G2::SNA: 
			{
				ip::Address addr;
				addr.value = r.Child().Pod<uint32>();
				break;
			}
			case G2::QNA: 
			{
				G2::Reader rqna( r.Child() );
				remote.address.value = rqna.Pod<uint32>();
				if(rqna.BytesLeft()) remote.port = rqna.Pod<uint16>();
			}
		}
	}

	if(qkey == 0) return;
	
	const IssuedHubs::iterator i = issued_.find(remote.address);
	if (i == issued_.end()) return;

	QueriableHub hub;
	hub = i->second;
	hub.proxy = proxy;
	hub.qkey = qkey;
	hub.keyIssued = util::now();
	pKeeper_->add(hub);

	if(hub.proxy.empty())
		verb2::sr << "Got query key for " << hub.endpoint << " Issued for self" << std::endl;
	else 
		verb2::sr << "Got query key for " << hub.endpoint << " Issued for " << hub.proxy << std::endl;

	if(needKeys_ > 0) --needKeys_;
}

void KeyGather::tick()
{
	if (periodPurge_.set()) 
		erase_if(issued_, OldKey(util::now(), 10));

	if (!needKeys_) return;
	if (!app::g2net()->online()) return;
	if (issued_.size() == MAX_ISSUE) return;

	std::vector <ip::Endpoint> fresh;
	fresh.reserve(MAX_ISSUE);
	app::g2net()->getFreshHubs(std::back_inserter(fresh), MAX_ISSUE);

	ip::Endpoint ep;
	verb1::sr << "KG nk:" << needKeys_ << " fr:" << fresh.size() << std::endl;

	for (std::size_t i = 0; ep.empty() && i < fresh.size(); ++i)
	{
		const ip::Address addr = fresh[i].address;
		const bool found = issued_.find(addr) != issued_.end() || pKeeper_->has(addr) || app::g2net()->isNeighbor(addr);
		if (!found) ep = fresh[i];
	}

	if (!ep.empty()) query(ep);
}

void KeyGather::query(ip::Endpoint e)
{
	G2::Packet qkr;
	G2::Writer w(qkr);

	QueriableHub hub;
	hub.endpoint = e;

	hub.keyIssued = util::now();

	if(app::firewalled())
	{
		hub.proxy = app::g2net()->RandomNeighbor();
		if(hub.proxy.empty()) return;

		w.Begin(G2::QKR);
		w.Begin(G2::QNA);
		w.Pod(hub.endpoint.address.value);
		w.Pod(hub.endpoint.port);
		w.Close(G2::QNA);
		w.Close(G2::QKR);

		verb3::sr << "Requesting query key from " << hub.endpoint << 
			" Using " << hub.proxy << " as proxy. Need keys: " << needKeys_ << std::endl;

		app::g2net()->sendTcp(hub.proxy.address, qkr);
	}
	else
	{
		const ip::Endpoint self = app::endpoint();
		assert(!self.empty());

		w.Begin(G2::QKR);
		w.Begin(G2::RNA);
		w.Pod(self.address.value);
		w.Pod(self.port);
		w.Close(G2::RNA);
		w.Close(G2::QKR);

		verb2::sr << "Requesting query key from " << hub.endpoint << 
			" Expecting direct reply. Want keys: " << needKeys_ << std::endl;

		app::g2net()->Send(qkr, hub.endpoint, ip::protocol::UDP);
	}

	issued_[hub.endpoint.address] = hub;

//	hub.KeyIssued(app::now());
//	app::GetHubCache()->Update(hub);
}

} // namespace srch

