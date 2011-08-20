/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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

#include <assert.h>
#include <functional>

#include <boost/bind.hpp>

#include "manager.hpp"
#include "../g2net.hpp"
#include "../hubcache.hpp"
#include "privatesearcher.hpp"
#include "../g2packet.hpp"
#include "../app.hpp"
#include "defs.hpp"
#include "../log.hpp"
#include "util.hpp"
#include "search.hpp"
#include "searchersholder.hpp"
#include "keykeeper.hpp"
#include "localhubs.hpp"
#include "keygather.hpp"
#include "search.hpp"
#include "keymanager.hpp"

namespace {

const std::time_t REST_TIME = 2 * 60;
const uint QKEY_DURATION = 60 * 60 * 6;
const uint SEARCHES_PER_ROUND = 3;
const uint MIN_QKEY_REQUESTS = 15;
/*
inline std::time_t RatedSince(std::time_t now, boost::shared_ptr<srch::PrivateSearcher> p)
{
	if(p->CountResults() > 2000) return 0;
	return p->Rate() * (now - p->SearchedTime());
}
*/

/*
struct NotSearched: public std::unary_function<ip::Address, bool>
{
	typedef srch::PrivateSearcher::Ptr SearcherPtr;

	NotSearched(SearcherPtr p): pSearcher(p) {}

	bool operator()(const G2::HubInfo& hub) const
	{
		return !pSearcher->searched(hub.GetAddress());
	}

	SearcherPtr pSearcher;
};
*/

}

namespace srch {

Manager::Manager():
	neighbors_(new LocalHubs),
	keyManager_(new KeyManager),
	search_(new Search(neighbors_.get(), keyManager_.get()))
{
}

Manager::~Manager()
{
}

void Manager::onPacketQA(const G2::Packet& pk, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	std::vector <ip::Address> dones;
	std::vector <ip::Endpoint> hints;

	if(proto == ip::protocol::UDP) dones.push_back(endpoint.address);

	uint tryAfter = 0;

	G2::Reader r(pk);
	while (r.Next())
	{
		switch (r.Type())
		{
			case G2::D:
			{
				dones.push_back(ip::Address(r.Child().Pod<uint32>()));
				break;
			}
			case G2::S:
			{
				const ip::Endpoint ep(r.Child().Pod<uint32>(), r.Child().Pod<uint16>(4));
				//if not found in keymanager, add to known hubs
				break;
			}
			case G2::FR:
			{
				G2::Reader rfr( r.Child() );
				dones.push_back(ip::Address(rfr.Pod<uint32>()));
				break;
			}
			case G2::RA:
			{
				tryAfter = r.Child().BytesLeft() == 2 ? r.Child().Pod<uint16>() : r.Child().Pod<uint32>();
				break;
			}
		}
	}

	Guid guid;
	r.Read(guid.bytes(), 16);

	for (std::size_t i = 0; i < dones.size(); ++i)
	{
		const ip::Address addr = dones[i];
		search_->done(guid, addr);
	}
}

void Manager::hubConnected(ip::Address addr)
{
	neighbors_->add(addr);
}

void Manager::hubDisconnected(ip::Address addr)
{
	neighbors_->remove(addr);
}

void Manager::detach(Searcher s) 
{ 
	search_->remove(s);
}

Searcher Manager::get(Guid guid) const 
{ 
	return search_->get(guid);
}

Searcher Manager::get(Id id) const 
{ 
	return search_->get(id); 
}

void Manager::dump(Container& c) const
{
	search_->dump(c);
}

void Manager::onPacketQH2(const G2::Packet& qh2, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	search_->hit(qh2, endpoint);
}

void Manager::onPacketQKA(const G2::Packet& qka, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	/*
	//std::cout << "GOT QKA from " << endpoint.ToString() << " need: " << requestKeys_ << std::endl;
	if(needKeys_ == 0) return;

	uint32 qkey = 0;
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
	
	G2::HubInfo hub = app::GetHubCache()->Find(remote.address);
	if(hub.Empty())
	{
		hub.SetEndpoint(remote);
		hub.Proxy(proxy);
	}

	hub.Seen(app::now());
	hub.QueryKey(qkey, app::now());
	app::GetHubCache()->Update(hub);

	if(hub.Proxy().empty())
		logger::adv << "Got query key for " << hub.GetEndpoint() << " Issued for self" << std::endl;
	else 
		logger::adv << "Got query key for " << hub.GetEndpoint() << " Issued for " << hub.Proxy() << std::endl;

	--needKeys_;
	*/
}

	/*
bool Manager::LocalSearch(PrivateSearcher::Ptr p)
{
	const std::time_t now = app::now();

	ip::Endpoint endpoint;
	for(NeighborsContainer::iterator i = neighbors_.begin(); i != neighbors_.end(); ++i)
	{
		const ip::Endpoint ep = i->first;
		std::time_t& ts = i->second;

		if(now - ts > REST_TIME && !p->searched(ep.address))
		{
			p->addSearched(ep.address);
			ts = now;
			endpoint = ep; 
			break;
		}
	}

	if(endpoint.empty()) return false;

	logger::adv << "Sending search request to neighboring hub: " << endpoint << std::endl;
	G2::Packet q2;
	p->buildQuery(q2);
	app::g2net()->Send(q2, endpoint, ip::protocol::TCP);

	return true;
}
	*/

	/*
bool Manager::ForeignSearch(PrivateSearcher::Ptr p)
{
	G2::HubInfo hub = app::GetHubCache()->GetSearchableHub(NotSearched(p));
	if(hub.Empty()) return false;
	if(!hub.IsKeyValid(app::now())) 
	{
		hub.DiscardKey();
		app::GetHubCache()->Update(hub);
		return false;
	}

	hub.SearchAfter(app::now() + g2::FOREIGN_HUB_SEARCH_PERIOD);
	p->addSearched(hub.GetAddress());

	logger::adv << "Sending search request to " << hub.GetEndpoint() << " QKey: " << hub.QueryKey() << std::endl;

	G2::Packet q2;
	ip::Endpoint returnEndpoint = hub.Proxy().empty() ? app::endpoint() : hub.Proxy();
	p->buildQuery(q2, returnEndpoint, hub.QueryKey());
	app::g2net()->Send(q2, hub.GetEndpoint(), ip::protocol::UDP);
	app::GetHubCache()->Update(hub);
	return true;
}
	*/

/*
void Manager::DoSearch()
{
	if (util::now() <= queue_.after()) return;

	PrivateSearcher::Ptr p = queue_.pop();
	assert(p);

	std::time_t after = util::now();

	if(LocalSearch(p) || ForeignSearch(p)) 
		after += std::min(p->fame(), static_cast <std::size_t>(5 * 60));
	else 
	{
		after += 60;
		NeedMoreKeys();
	}

	queue_.push(p, after);
}
	*/

	/*
void Manager::NeedMoreKeys()
{
	needKeys_ = MIN_QKEY_REQUESTS;
}
	*/

void Manager::tick()
{
	search_->tick();
	keyManager_->tick();

	/*
	if(periodSearch_.set()) DoSearch();
	if(needKeys_ && periodQueryKey_.set()) RequestMoreKeys();
	*/
}

	/*
void Manager::RequestMoreKeys()
{
	G2::HubInfo hub = app::GetHubCache()->GetHubWithoutKey();
	if(hub.Empty()) return;
	if(app::g2net()->IsNeighbor(hub.GetEndpoint().address)) return;

	G2::Packet qkr;
	G2::Writer w(qkr);

	if(app::firewalled())
	{
		const ip::Endpoint proxy = app::g2net()->RandomNeighbor();
		if(proxy.empty()) return;

		hub.Proxy(proxy);

		w.Begin(G2::QKR);
		w.Begin(G2::QNA);
		w.Pod(hub.GetAddress().value);
		w.Pod(hub.GetPort());
		w.Close(G2::QNA);
		w.Close(G2::QKR);

		logger::adv << "Requesting query key from " << hub.GetEndpoint() << 
			" Using " << hub.Proxy() << " as proxy. Want keys: " << needKeys_ << std::endl;

		app::g2net()->Send(qkr, hub.Proxy(), ip::protocol::TCP);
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

		logger::adv << "Requesting query key from " << hub.GetEndpoint() << 
			" Expecting direct reply. Want keys: " << needKeys_ << std::endl;

		app::g2net()->Send(qkr, hub.GetEndpoint(), ip::protocol::UDP);
	}

	hub.KeyIssued(app::now());
	app::GetHubCache()->Update(hub);
}
	*/

void Manager::HubConnected(ip::Endpoint ep)
{
	//neighbors_[ep] = 0;
}

void Manager::HubDisconnected(ip::Endpoint ep)
{
	/*
	neighbors_.erase(ep);
	app::GetHubCache()->DiscardProxy(ep.address);
	*/
}

Searcher Manager::create(const Criteria& c, Initiator t)
{
	return search_->create(c, t);
}

} //namespace srch

