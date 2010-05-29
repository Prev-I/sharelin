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

#include "g2search.hpp"
#include "g2net.hpp"
#include "hubcache.hpp"
#include "g2searcher.hpp"
#include "time.hpp"
#include "verbose.hpp"
#include "g2packet.hpp"
#include <boost/bind.hpp>
#include <assert.h>
#include "application.hpp"

extern Verbose verb;

G2Search::G2Search(Application& app):
	app_(app),
	requestKeys_(0),
	periodSearch_(Time::Seconds(1)),
	periodQueryKeys_(Time::Seconds(1))
{
}

void G2Search::Start()
{
	app_.pNet->AddHandler(G2::PacketType::QKA, boost::bind(&G2Search::OnQKA, this, _1, _2, _3));
	app_.pNet->AddHandler(G2::PacketType::QH2, boost::bind(&G2Search::OnQH2, this, _1, _2, _3));
}

void G2Search::OnQH2(const G2::Packet& qh2, IP::Endpoint endpoint, IP::Protocol::Type proto)
{
	GUID guid;
	qh2.payload.read(guid.Bytes(), 16, 1);

	std::cout << "QH2" << std::endl;
	SearchersContainer::iterator i = searchers_.find(guid);
	if(i != searchers_.end())
		i->second->OnHit(qh2, endpoint);
}

void G2Search::OnQKA(const G2::Packet& qka, IP::Endpoint endpoint, IP::Protocol::Type proto)
{
	//std::cout << "GOT QKA from " << endpoint.ToString() << " need: " << requestKeys_ << std::endl;
	if(requestKeys_ == 0) return;

	HubWithKey hub;
	hub.keyTime = Time::Now();
	hub.endpoint = endpoint;
	hub.returnEndpoint = app_.pNet->SelfInfo().endpoint;
	for(G2::PacketConstIterator i = qka.packets.begin(); i != qka.packets.end(); ++i)
	{
		switch(i->type)
		{
			case G2::PacketType::QK: hub.key = i->payload.read_pod<uint32>(); break;
		/*	case G2::PacketType::QNA:
			{
				 i->payload.read_pod(endpoint.ip.value);
				 if(i->payload.size() == 6)
					 i->payload.read_pod(endpoint.port, 4);
				 else
				 {
					 try
					 {
						 endpoint = keyGather_.Retrieve(endpoint.ip);
					 }
					 catch(KeyGather::Error&)
					 {
						 return;
					 }
				 }
				 break;
			}
			*/
		}
	}

	hubs_[hub.endpoint.ip] = hub;
	assert(requestKeys_ > 0);
	--requestKeys_;
	//for(SearchersType::iterator i = searchers_.begin(); i != searchers_.end(); ++i)
	//	i->second->AddQHub(hub);
}

inline std::time_t RatedSince(std::time_t now, boost::shared_ptr<G2Searcher> p)
{
	return p->Rate() * (now - p->SearchedTime());
}

G2Search::QueryHubsContainer::iterator G2Search::RandomHub() 
{
	QueryHubsContainer::iterator i = hubs_.begin();
	for(uint n = std::rand() % hubs_.size(); n; ++i, --n)
		assert(i != hubs_.end());
	assert(i != hubs_.end());
	return i;
}

G2Search::SearcherPtr G2Search::SelectSearcher()
{
	if(searchers_.empty()) return SearcherPtr();

	const std::time_t now = Time::Now();
	SearchersContainer::iterator imax = searchers_.begin();

	for(SearchersContainer::iterator i = searchers_.begin(); i != searchers_.end(); ++i)
	{
		if(i->second->SearchedTime() == 0) return i->second;

		if(RatedSince(now, i->second) > RatedSince(now, imax->second))
			imax = i;
	}
	return RatedSince(now, imax->second) >= BASE_RATE ? imax->second : SearcherPtr();
}

void G2Search::DoSearch()
{
	SearcherPtr p = SelectSearcher();
	if(!p) return;

	for(uint i = 0; i < SEARCHES_PER_ROUND && !hubs_.empty(); ++i)
	{
		QueryHubsContainer::iterator iHub = RandomHub();
		HubWithKey& hub = iHub->second;

		if(Time::Since(hub.searchedTime) < HUB_REST_TIME) 
		{
			NeedMoreHubs();
			continue;
		}

		if(p->AddSearched(hub.endpoint.ip))
		{
			hub.searchedTime = Time::Now();
			G2::Packet packet;
			p->BuildQuery(packet, hub.returnEndpoint, hub.key);
			std::cout << "Sending" << std::endl;
			app_.pNet->Send(packet, hub.endpoint, IP::Protocol::UDP);
			p->SetRate(p->Rate() / 2 + 1);
		}
		else NeedMoreHubs();
		p->SetSearchedTime(Time::Now());

		if(Time::Since(hub.keyTime) > QKEY_DURATION)
		{
			hubs_.erase(iHub);
		}
	}
}

void G2Search::DoGatherKeys()
{
	if(requestKeys_ == 0) return;
	assert(requestKeys_ > 0);

	IP::Endpoint endpoint;

	try { endpoint = app_.pHubCache->RandomEndpoint(); }
	catch (HubCache::NotFound&) { return; }

	if(hubs_.find(endpoint.ip) != hubs_.end()) return;

	--requestKeys_;

	IP::Endpoint returnEndpoint;
	G2::Packet qkr(G2::PacketType::QKR);
	if(app_.pNet->IsDirect())
	{
		returnEndpoint = app_.pNet->SelfInfo().endpoint;
		G2::PacketIterator i = qkr.packets.add(G2::PacketType::RNA);
		i->payload.write_pod(returnEndpoint.ip.value);
		i->payload.write_pod(returnEndpoint.port);
		//std::cout << "Sending QKR via UDP (Ret: " << returnEndpoint.ToString() << ", To: " << endpoint.ToString() << " )" << std::endl;
		app_.pNet->Send(qkr, endpoint, IP::Protocol::UDP);
	}
	else
	{
		std::cout << "FIREWALLED SEARCH not supported" << std::endl;
		return;
		/*returnEndpoint = net_.RandomHub(); //throws Error
		G2::PacketIterator i = qkr.packets.add(G2::PacketType::QNA);
		i->payload.write_pod(endpoint.ip.value);
		i->payload.write_pod(endpoint.port);
		net_.Send(qkr, returnEndpoint, IP::Protocol::TCP);
		*/
	}
}

void G2Search::OnTimer()
{
	if(hubs_.empty()) NeedMoreHubs();
	if(!searchers_.empty() && !hubs_.empty() && periodSearch_.Set()) DoSearch();
	if(periodQueryKeys_.Set()) DoGatherKeys();
}

G2Search::SearcherPtr G2Search::Create(const SearchCriteria& criteria, G2Search::Type t, uint rate)
{
	GUID guid;
	guid.Generate();

	SearcherPtr p = SearcherPtr(new G2Searcher(criteria, rate, guid, t == G2Search::USER ? idgen_.Get() : 0));
	searchers_[guid] = p;
	return p;
}
void G2Search::Detach(G2Search::SearcherPtr pSearcher)
{
	for(SearchersContainer::iterator i = searchers_.begin(); i != searchers_.end(); ++i)
		if(i->second == pSearcher)
		{
			searchers_.erase(i);
			break;
		}
}

G2Search::SearchersContainer::iterator G2Search::Find(GUID guid)
{
	SearchersContainer::iterator i = searchers_.find(guid);
	if(i == searchers_.end())
		throw Error("Bad guid");
	return i;
}

G2Search::SearcherPtr G2Search::Get(GUID guid)
{
	return Find(guid)->second;
}

G2Search::SearcherPtr G2Search::Get(ID id)
{
	for(SearchersContainer::iterator i = searchers_.begin(); i != searchers_.end(); ++i)
		if(i->second->GetID() == id)
			return i->second;
	throw Error("Bad guid");
}

