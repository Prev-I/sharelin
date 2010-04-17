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

#include "g2search.hpp"
#include "g2net.hpp"
#include "hubcache.hpp"
#include "g2searcher.hpp"
#include "time.hpp"
#include "verbose.hpp"
#include <iostream>
#include "g2packet.hpp"
#include <boost/bind.hpp>
#include <assert.h>

extern Verbose verb;

G2Search::G2Search(ba::io_service& io, G2Net& net):
	io_(io), 
	timer_(io, boost::posix_time::seconds(1)), 
	net_(net), 
	requestKeys_(0)

{
	net_.AddHandler(G2::PacketType::QKA, boost::bind(&G2Search::OnQKA, this, _1, _2, _3));
	net_.AddHandler(G2::PacketType::QH2, boost::bind(&G2Search::OnQH2, this, _1, _2, _3));
	timer_.async_wait(boost::bind(&G2Search::OnTimer, this));
}

void G2Search::OnQH2(const G2::Packet& qh2, Net::Endpoint endpoint, Net::Protocol::Type proto)
{
	GUID guid;
	qh2.payload.read(guid.bytes, 16, 1);

	SearchersType::iterator i = searchers_.find(guid);
	if(i != searchers_.end())
		i->second->OnHit(qh2, endpoint);
}

void G2Search::OnQKA(const G2::Packet& qka, Net::Endpoint endpoint, Net::Protocol::Type proto)
{
	HubWithKey hub;
	hub.endpoint = endpoint;
	hub.returnEndpoint = net_.SelfInfo().endpoint;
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

	queryHubs_[hub.endpoint.ip] = hub;
	for(SearchersType::iterator i = searchers_.begin(); i != searchers_.end(); ++i)
		i->second->AddQHub(hub);
}

void G2Search::RequestMoreKeys()
{
	const std::size_t max = 50;
	if(keyGather_.CountHubs() < max)
	{
		std::list <Net::Endpoint> eps;
		net_.hubCache.Dump(std::back_inserter(eps), 
				boost::bind(&HubInfo::endpoint, _1));
		for(std::list <Net::Endpoint>::iterator i = eps.begin(); i != eps.end(); ++i)
			keyGather_.Add(*i);
	}

	requestKeys_ = max;
}

void G2Search::OnTimer()
{
	SearchRound();
	GatherRound();

	timer_.expires_from_now(boost::posix_time::seconds(1));
	timer_.async_wait(boost::bind(&G2Search::OnTimer, this));
}

void G2Search::RotateSearches()
{
	int count = pending_.size();
	while(count --> 0 && pending_.front()->Rate() == 0)
	{
		pending_.push_back(pending_.front());
		pending_.pop_front();
	}

}

void G2Search::SearchRound()
{
	RotateSearches();

	if(pending_.empty() || pending_.front()->Rate() == 0) return;

	SearcherPtr pSearcher = pending_.front();

	int rate = pSearcher->Rate();
	while(rate --> 0)
	{
		HubWithKey hub;
		if(pSearcher->GetQHub(hub))
		{
			pSearcher->AddSearched(hub.endpoint.ip);
			//std::cout << "SEARCHING: " << hub.endpoint.ToString() << std::endl;
			G2::Packet packet;
			pSearcher->BuildQuery(packet, hub.returnEndpoint, hub.key);
			net_.Send(packet, hub.endpoint, Net::Protocol::UDP);
		}
		else 
		{
			RequestMoreKeys();
			break;
		}
	}
}

void G2Search::GatherRound()
{
	int count = 3;
	try
	{
		while(count --> 0 && requestKeys_ > 0)
		{
			--requestKeys_;
			//std::cout << requestKeys_ << std::endl;
			while(queryHubs_.find(keyGather_.Front().ip) != queryHubs_.end())
				keyGather_.PopFront();

			Net::Endpoint endpoint = keyGather_.Front();
			Net::Endpoint returnEndpoint;
			G2::Packet qkr(G2::PacketType::QKR);
			if(net_.IsDirect())
			{
				returnEndpoint = net_.SelfInfo().endpoint;
				G2::PacketIterator i = qkr.packets.add(G2::PacketType::RNA);
				i->payload.write_pod(returnEndpoint.ip.value);
				i->payload.write_pod(returnEndpoint.port);
				//std::cout << "Sending QKR via UDP (Ret: " << returnEndpoint.ToString() << ", To: " << endpoint.ToString() << " )" << std::endl;
				net_.Send(qkr, endpoint, Net::Protocol::UDP);
			}
			else
			{
				std::cout << "FIREWALLED SEARCH not supported" << std::endl;
				return;
				/*returnEndpoint = net_.RandomHub();
				G2::PacketIterator i = qkr.packets.add(G2::PacketType::QNA);
				i->payload.write_pod(endpoint.ip.value);
				i->payload.write_pod(endpoint.port);
				net_.Send(qkr, returnEndpoint, Net::Protocol::TCP);
				*/
			}
			keyGather_.Requested(endpoint, returnEndpoint);

			
		}
	}
	catch (KeyGather::Error&) {  }
	catch (G2Net::Error&) {}  
}

G2Search::SearcherPtr G2Search::Create(const SearchCriteria& criteria, uint8 rate, bool assignID)
{
	GUID guid;
	guid.Generate();

	ID id = assignID ? idgen_.Get() : 0;
	SearcherPtr p = SearcherPtr(new G2Searcher(criteria, rate, guid, id));
	searchers_[guid] = p;
	pending_.push_back(p);
	for(QueryHubsContainer::iterator i = queryHubs_.begin(); i != queryHubs_.end(); ++i)
		p->AddQHub(i->second);
	return p;
}
/*
void G2Search::Attach(G2Search::SearcherPtr pSearcher)
{
	pSearcher->id = pSearcher->type == G2Searcher::USER ? idgen_.Get() : 0;
	pSearcher->guid.Generate();
	searchers_[pSearcher->guid] = pSearcher;
	pending_.push_back(pSearcher);
	for(QueryHubsContainer::iterator i = queryHubs_.begin(); i != queryHubs_.end(); ++i)
		pSearcher->AddQHub(i->second);
}
*/
void G2Search::Detach(G2Search::SearcherPtr pSearcher)
{
	for(SearchersType::iterator i = searchers_.begin(); i != searchers_.end(); ++i)
		if(i->second == pSearcher)
		{
			searchers_.erase(i);
			break;
		}

	for(PendingSearchers::iterator i = pending_.begin(); i != pending_.end(); ++i)
		if(*i == pSearcher)
		{
			pending_.erase(i);
			break;
		}
}

G2Search::SearchersType::iterator G2Search::Find(GUID guid)
{
	SearchersType::iterator i = searchers_.find(guid);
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
	for(SearchersType::iterator i = searchers_.begin(); i != searchers_.end(); ++i)
		if(i->second->GetID() == id)
			return i->second;
	throw Error("Bad guid");
}

