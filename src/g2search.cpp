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
#include "system.hpp"

extern Verbose verb;

G2Search::G2Search():
	requestKeys_(0),
	periodSearch_(Time::Seconds(1)),
	periodQueryKeys_(Time::Seconds(1))
{
}

void G2Search::Start()
{
	System::GetG2Network()->AddHandler(g2::QKA, boost::bind(&G2Search::OnQKA, this, _1, _2, _3));
	System::GetG2Network()->AddHandler(g2::QH2, boost::bind(&G2Search::OnQH2, this, _1, _2, _3));
}

void G2Search::OnQH2(const g2::Packet& qh2, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	GUID guid;
	g2::Reader r(qh2);
	r.Skip(1);
	r.Read(guid.Bytes(), 16);

	SearchersContainer::iterator i = searchers_.find(guid);
	if(i != searchers_.end())
		i->second->OnHit(qh2, endpoint);
}

void G2Search::OnQKA(const g2::Packet& qka, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	//std::cout << "GOT QKA from " << endpoint.ToString() << " need: " << requestKeys_ << std::endl;
	if(requestKeys_ == 0) return;

	HubWithKey hub;
	hub.keyTime = Time::Now();
	hub.endpoint = endpoint;
	hub.returnEndpoint = System::GetG2Network()->SelfInfo().endpoint;

	g2::Reader r(qka);
	while(r.Next())
	{
		switch(r.Type())
		{
			case g2::QK: hub.key = r.Follow().Pod<uint32>(); break;
		}
	}

	hubs_[hub.endpoint.address] = hub;
	assert(requestKeys_ > 0);
	--requestKeys_;

	//for(G2::PacketConstIterator i = qka.packets.begin(); i != qka.packets.end(); ++i)
	//{
	//	switch(i->type)
	//	{
	//		case G2::PacketType::QK: hub.key = i->payload.read_pod<uint32>(); break;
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
	//	}
	//}

	//for(SearchersType::iterator i = searchers_.begin(); i != searchers_.end(); ++i)
	//	i->second->AddQHub(hub);
}

inline std::time_t RatedSince(std::time_t now, boost::shared_ptr<G2Searcher> p)
{
	if(p->CountResults() > 2000) return 0;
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

		if(p->AddSearched(hub.endpoint.address))
		{
			hub.searchedTime = Time::Now();
			g2::Packet packet;
			p->BuildQuery(packet, hub.returnEndpoint, hub.key);
			System::GetG2Network()->Send(packet, hub.endpoint, ip::protocol::UDP);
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

	ip::Endpoint endpoint;

	try { endpoint = System::GetHubCache()->RandomEndpoint(); }
	catch (HubCache::NotFound&) { return; }

	if(hubs_.find(endpoint.address) != hubs_.end()) return;

	--requestKeys_;

	ip::Endpoint returnEndpoint;
	if(System::GetG2Network()->IsDirect())
	{
		returnEndpoint = System::GetG2Network()->SelfInfo().endpoint;

		g2::Packet qkr;
		g2::Writer w(qkr);
		w.Begin(g2::QKR);
		w.Begin(g2::RNA);
		w.Pod(returnEndpoint.address.value);
		w.Pod(returnEndpoint.port);
		w.Close(g2::RNA);
		w.Close(g2::QKR);
		System::GetG2Network()->Send(qkr, endpoint, ip::protocol::UDP);


		/*
		g2::Packet qkr;
		g2::Writer(qkr);
		g2.Begin(g2::QKR);
		returnEndpoint = app_.pNet->SelfInfo().endpoint;
		w.Begin(g2::RNA);
		//G2::PacketIterator i = qkr.packets.add(G2::PacketType::RNA);
		w.Pod(returnEndpoint.address.value);
		w.Pod(returnEndpoint.port);
		w.Close(g2::RNA);

		w.Close(g2::QKR);
		app_.pNet->Send(qkr, endpoint, ip::protocol::UDP);
		*/
		//i->payload.write_pod(returnEndpoint.port);
		//std::cout << "Sending QKR via UDP (Ret: " << returnEndpoint.ToString() << ", To: " << endpoint.ToString() << " )" << std::endl;
	}
	else
	{
	//	std::cout << "FIREWALLED SEARCH not supported" << std::endl;
		return;
		/*returnEndpoint = net_.RandomHub(); //throws Error
		G2::PacketIterator i = qkr.packets.add(G2::PacketType::QNA);
		i->payload.write_pod(endpoint.address.value);
		i->payload.write_pod(endpoint.port);
		net_.Send(qkr, returnEndpoint, ip::protocol::TCP);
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

