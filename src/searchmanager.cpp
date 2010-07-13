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

#include "searchmanager.hpp"
#include "g2net.hpp"
#include "hubcache.hpp"
#include "searcher.hpp"
#include "g2packet.hpp"
#include <boost/bind.hpp>
#include <assert.h>
#include "system.hpp"
#include "searchdefs.hpp"

namespace {

inline std::time_t RatedSince(std::time_t now, boost::shared_ptr<Search::Searcher> p)
{
	if(p->CountResults() > 2000) return 0;
	return p->Rate() * (now - p->SearchedTime());
}

const std::time_t HUB_REST_TIME = 5;
const uint QKEY_DURATION = 60 * 60 * 6;
const uint SEARCHES_PER_ROUND = 3;

}

namespace Search {

Manager::Manager():
	requestKeys_(0),
	periodSearch_(Time::Seconds(1)),
	periodQueryKeys_(Time::Seconds(1))
{
}

void Manager::Start()
{
	System::GetNetwork()->AddHandler(g2::QKA, boost::bind(&Manager::OnQKA, this, _1, _2, _3));
	System::GetNetwork()->AddHandler(g2::QH2, boost::bind(&Manager::OnQH2, this, _1, _2, _3));
}

unsigned Manager::CountUserSearches() const
{
	unsigned n = 0;

	for(SearchersContainer::const_iterator i = searchers_.begin(); i != searchers_.end(); ++i)
		if(i->second->GetID()) ++n;

	return n;
}

void Manager::OnQH2(const g2::Packet& qh2, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	GUID guid;
	g2::Reader r(qh2);
	r.Skip(1);
	r.Read(guid.Bytes(), 16);

	SearchersContainer::iterator i = searchers_.find(guid);
	if(i != searchers_.end())
		i->second->OnHit(qh2, endpoint);
}

void Manager::OnQKA(const g2::Packet& qka, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	//std::cout << "GOT QKA from " << endpoint.ToString() << " need: " << requestKeys_ << std::endl;
	if(requestKeys_ == 0) return;

	G2::SearchableHub hub;
	hub.keyTime = System::Now();
	hub.endpoint = endpoint;
	hub.returnEndpoint = System::GetEndpoint();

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

Manager::SearcherPtr Manager::SelectSearcher()
{
	if(searchers_.empty()) return SearcherPtr();

	const std::time_t now = System::Now();
	SearchersContainer::iterator imax = searchers_.begin();

	for(SearchersContainer::iterator i = searchers_.begin(); i != searchers_.end(); ++i)
	{
		if(i->second->SearchedTime() == 0) return i->second;

		if(RatedSince(now, i->second) > RatedSince(now, imax->second))
			imax = i;
	}
	return RatedSince(now, imax->second) >= BASE_RATE ? imax->second : SearcherPtr();
}

bool Manager::LocalSearch(SearcherPtr p)
{
	const std::time_t now = System::Now();

	ip::Endpoint endpoint;
	for(NeighborsContainer::iterator i = neighbors_.begin(); i != neighbors_.end(); ++i)
	{
		endpoint = i->first;
		std::time_t& ts = i->second;

		if(now - ts > HUB_REST_TIME && p->AddSearched(endpoint.address))
		{
			ts = now;
			break;
		}
	}

	if(endpoint.Empty()) return false;

	g2::Packet q2;
	p->BuildQuery(q2);
	System::GetNetwork()->Send(q2, endpoint, ip::protocol::TCP);

	return true;
}

bool Manager::ForeignSearch(SearcherPtr p)
{
	if(hubs_.empty()) return false;

	QueryHubsContainer::iterator i = hubs_.begin();
	for(uint n = std::rand() % hubs_.size(); n; ++i, --n);
	assert(i != hubs_.end());

	const std::time_t now = System::Now();

	G2::SearchableHub& hub = i->second;
	if(now - hub.searchedTime <= HUB_REST_TIME || !p->AddSearched(hub.endpoint.address))
		return false;

	hub.searchedTime = now;
	g2::Packet q2;
	p->BuildQuery(q2, hub.returnEndpoint, hub.key);
	System::GetNetwork()->Send(q2, hub.endpoint, ip::protocol::UDP);

	return true;
}


void Manager::DoSearch()
{
	SearcherPtr p = SelectSearcher();
	if(!p) return;
	p->SetSearchedTime(System::Now());

	if(LocalSearch(p) || ForeignSearch(p))
		p->SetRate(p->Rate() / 2 + 1);
	else NeedMoreHubs();
}

void Manager::DoGatherKeys()
{
	if(requestKeys_ == 0) return;
	assert(requestKeys_ > 0);

	ip::Endpoint endpoint;

	try { endpoint = System::GetHubCache()->RandomEndpoint(); }
	catch (HubCache::NotFound&) { return; }

	if(hubs_.find(endpoint.address) != hubs_.end()) return;

	--requestKeys_;

	ip::Endpoint returnEndpoint;
	if(!System::Firewalled())
	{
		//std::cout << "not firewalled" << std::endl;
		returnEndpoint = System::GetEndpoint();
		//std::cout << returnEndpoint << std::endl;

		g2::Packet qkr;
		g2::Writer w(qkr);
		w.Begin(g2::QKR);
		w.Begin(g2::RNA);
		w.Pod(returnEndpoint.address.value);
		w.Pod(returnEndpoint.port);
		w.Close(g2::RNA);
		w.Close(g2::QKR);
		System::GetNetwork()->Send(qkr, endpoint, ip::protocol::UDP);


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
		//std::cout << "FIREWALLED SEARCH not supported" << std::endl;
		return;
		/*returnEndpoint = net_.RandomHub(); //throws Error
		G2::PacketIterator i = qkr.packets.add(G2::PacketType::QNA);
		i->payload.write_pod(endpoint.address.value);
		i->payload.write_pod(endpoint.port);
		net_.Send(qkr, returnEndpoint, ip::protocol::TCP);
		*/
	}
}

void Manager::OnTimer()
{
	if(hubs_.empty()) NeedMoreHubs();
	if(!searchers_.empty() && periodSearch_.Set()) DoSearch();
	if(periodQueryKeys_.Set()) DoGatherKeys();
}

void Manager::HubConnected(ip::Endpoint ep)
{
	neighbors_[ep] = 0;
}

void Manager::HubDisconnected(ip::Endpoint ep)
{
	neighbors_.erase(ep);
}

Manager::SearcherPtr Manager::Create(const Criteria& criteria, Manager::Type t, uint rate)
{
	GUID guid;
	guid.Generate();

	SearcherPtr p = SearcherPtr(new Searcher(criteria, rate, guid, t == Manager::USER ? idgen_.Get() : 0));
	searchers_[guid] = p;
	return p;
}
void Manager::Detach(Manager::SearcherPtr pSearcher)
{
	for(SearchersContainer::iterator i = searchers_.begin(); i != searchers_.end(); ++i)
		if(i->second == pSearcher)
		{
			searchers_.erase(i);
			break;
		}
}

Manager::SearchersContainer::iterator Manager::Find(GUID guid)
{
	SearchersContainer::iterator i = searchers_.find(guid);
	if(i == searchers_.end())
		throw Error("Bad guid");
	return i;
}

Manager::SearcherPtr Manager::Get(GUID guid)
{
	return Find(guid)->second;
}

Manager::SearcherPtr Manager::Get(ID id)
{
	for(SearchersContainer::iterator i = searchers_.begin(); i != searchers_.end(); ++i)
		if(i->second->GetID() == id)
			return i->second;
	throw Error("Bad guid");
}

} //namespace Search

