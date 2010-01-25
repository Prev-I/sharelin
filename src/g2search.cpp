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
	searchStarted_(0),
	gatherStarted_(0),
	searchActive_(false),
	gatherActive_(false)

{
	net_.AddHandler(G2::PacketType::QKA, boost::bind(&G2Search::OnQKA, this, _1, _2, _3));
	timer_.async_wait(boost::bind(&G2Search::OnTimer, this));
}

void G2Search::OnQKA(const G2::Packet& qka, Net::Endpoint endpoint, Net::Protocol::Type proto)
{
	uint32 qkey = 0;
	Net::Endpoint returnEndpoint = net_.SelfInfo().endpoint;
	for(G2::PacketConstIterator i = qka.packets.begin(); i != qka.packets.end(); ++i)
	{
		switch(i->type)
		{
			case G2::PacketType::QK: i->payload.read_pod(qkey); break;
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
	keyKeeper_.AddKey(endpoint, returnEndpoint, qkey);
}

void G2Search::OnTimer()
{
	if(!searchers_.empty() )
		ManageRounds();


	timer_.expires_from_now(boost::posix_time::seconds(1));
	timer_.async_wait(boost::bind(&G2Search::OnTimer, this));
}

void G2Search::ManageRounds()
{
	if(searchActive_) SearchRound();
	else if (Time::Since(searchStarted_) > 60)
	{
		bool searchNeeded = false;
		for(SearchersType::iterator i = searchers_.begin(); 
				i != searchers_.end(); ++i)
			if(i->second->rate)
			{
				searchNeeded = true;
				break;
			}
		if(searchNeeded) 
		{
			verb.adv << "Starting new search round" << verb.flush;
			pending_.clear();
			for(SearchersType::iterator i = searchers_.begin(); 
					i != searchers_.end(); ++i)
				pending_.push_back(i->second);
			std::random_shuffle(pending_.begin(), pending_.end());
			searchStarted_ = Time::Now();
			searchActive_ = true;
		}
	}

	if(gatherActive_) GatherRound();
	else if (Time::Since(gatherStarted_) > 3 * 60 && keyKeeper_.Size() < 200)
	{
		keyGather_.Clear();
		std::list <Net::Endpoint> eps;
		net_.hubCache.Dump(std::back_inserter(eps), 
				boost::bind(&HubInfo::endpoint, _1));
		for(std::list <Net::Endpoint>::iterator i = eps.begin(); i != eps.end(); ++i)
			keyGather_.Add(*i);
		gatherStarted_ = Time::Now();
		gatherActive_ = true;
	}
}

void G2Search::SearchRound()
{
	while(!pending_.empty() && pending_.front()->rate == 0)
		pending_.erase(pending_.begin());

	if(pending_.empty()) return;

	SearcherPtr pSearcher = pending_.front();
	pending_.erase(pending_.begin());

	int rate = pSearcher->rate;
	int attempts = rate * 3;
	while(rate > 0 && attempts > 0)
	{
		try
		{
			HubWithKey hub = keyKeeper_.Top();
			if(!pSearcher->Searched(hub.endpoint.ip))
			{
				std::cout << "SEARCHING: " << hub.endpoint.ToString() << std::endl;
				--rate;
				G2::Packet packet;
				pSearcher->BuildQuery(packet, hub.returnEndpoint, hub.key);
				net_.Send(packet, hub.endpoint, Net::Protocol::UDP);
				pSearcher->AddSearched(hub.endpoint.ip);

			}
			keyKeeper_.Move();
		}
		catch(KeyKeeper::Error& )
		{
			searchActive_ = false;
			break;
		}
		--attempts;
	}
	if(attempts == 0) searchActive_ = false;
}

void G2Search::GatherRound()
{
	int count = 3;
	try
	{
		while(count > 0)
		{
			while(keyKeeper_.Has(keyGather_.Front().ip))
				keyGather_.PopFront();

			Net::Endpoint endpoint = keyGather_.Front();
			--count;
			Net::Endpoint returnEndpoint;
			G2::Packet qkr(G2::PacketType::QKR);
			if(net_.IsDirect())
			{
				returnEndpoint = net_.SelfInfo().endpoint;
				G2::PacketIterator i = qkr.packets.add(G2::PacketType::RNA);
				i->payload.write_pod(returnEndpoint.ip.value);
				i->payload.write_pod(returnEndpoint.port);
				std::cout << "Sending QKR via UDP (Ret: " << returnEndpoint.ToString() << ", To: " << endpoint.ToString() << " )" << std::endl;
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
	catch (KeyGather::Error&) { gatherActive_ = false; }
	catch (G2Net::Error&) { gatherActive_ = false; }
}

void G2Search::Attach(G2Search::SearcherPtr pSearcher)
{
	pSearcher->id = pSearcher->type == G2Searcher::USER ? idgen_.Get() : 0;
	pSearcher->guid.Generate();
	searchers_[pSearcher->guid] = pSearcher;
	pending_.push_back(pSearcher);
}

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

