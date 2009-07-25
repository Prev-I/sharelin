/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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

#include "searchmanager.h"
#include "misc.h"
#include "hubcache.h"
#include "g2packet.h"
#include "settings.h"
#include "netmanager.h"
#include "g2node.h"
#include "verbose.h"
#include "settings.h"
#include <boost/bind.hpp>
extern Settings settings;
extern Verbose verb;
extern Settings settings;
extern HubCache hub_cache;
extern NetManager net_manager;

const time_t max_search_time = 60 * 5;

bool ValidateResult(const srch::Criteria& criteria, const srch::Hit& hit);

template <typename T> void InsertHash(G2Packet& q2, const T& hash, uint size, const std::string& prefix)
{
		G2Packet::iterator child;
		child = q2.AddPacket(G2_PACKET_URN);
		child->WriteString(prefix);
		child->WriteByte(0);
		child->Write(hash.Get(), size);
}

SearchManager::SearchManager()
{
	period_search_.SetSeconds(1);
	period_qkeys_.SetSeconds(30);
}

G2Packet Search::BuildQ2()
{
	G2Packet q2(G2_PACKET_Q2, guid_.bytes, 16);
	
	G2Packet::iterator child;
	
	if(criteria_.max || criteria_.min) 
	{
		child = q2.AddPacket(G2_PACKET_SZR);
		child->Write64(criteria_.min);
		child->Write64(criteria_.max);
	}
	
	if(!criteria_.dn.empty())
		q2.AddPacket(G2Packet(G2_PACKET_DN, (const byte*) criteria_.dn.c_str(), criteria_.dn.size()));
	
	if(criteria_.bp.Empty() && !criteria_.sha1.Empty()) 
		InsertHash(q2, criteria_.sha1, Hashes::SHA1::Size(), "sha1");
		
	if(criteria_.bp.Empty() && !criteria_.ttr.Empty()) 
		InsertHash(q2, criteria_.ttr, Hashes::TTR::Size(), "ttr");
	
	if(!criteria_.md5.Empty()) 
		InsertHash(q2, criteria_.md5, Hashes::MD5::Size(), "md5");
	
	if(!criteria_.ed2k.Empty()) 
		InsertHash(q2, criteria_.ed2k, Hashes::ED2K::Size(), "ed2k");
	
	if(!criteria_.bp.Empty()) 
		InsertHash(q2, criteria_.bp, Hashes::BP::Size(), "bp");
	

	/*	if(criteria_.bp.Empty() && !criteria_.sha1.Empty()) 
	{
		
		child = q2.AddPacket(G2_PACKET_URN);
		child->WriteString("sha1");
		child->WriteByte(0);
		child->Write(criteria_.sha1.Get(), Hashes::SHA1::Size());
	}
		
	if(criteria_.bp.Empty() && !criteria_.ttr.Empty()) {
		child = q2.AddPacket(G2_PACKET_URN);
		child->WriteString("ttr");
		child->WriteByte(0);
		child->Write(criteria_.ttr.Get(), Hashes::TTR::Size());
	}
	
	if(!criteria_.md5.Empty()) {
		child = q2.AddPacket(G2_PACKET_URN);
		child->WriteString("md5");
		child->WriteByte(0);
		child->Write(criteria_.md5.Get(), Hashes::MD5::Size());
	}
	
	if(!criteria_.ed2k.Empty()) {
		child = q2.AddPacket(G2_PACKET_URN);
		child->WriteString("ed2k");
		child->WriteByte(0);
		child->Write(criteria_.ed2k.Get(), Hashes::ED2K::Size());
	}
	
	if(!criteria_.bp.Empty()) {
		child = q2.AddPacket(G2_PACKET_URN);
		child->WriteString("bp");
		child->WriteByte(0);
		child->Write(criteria_.bp.Get(), Hashes::BP::Size());
	}
*/	
	return q2;
}
	
void SearchManager::SendQueryKeyRequests()
{
	const size_t hubs_few = 20;
	const size_t max_requests = 20;
	if(address_list_.size() < hubs_few)
		hub_cache.Dump(std::back_inserter(address_list_), boost::bind(&HubInfo::address, _1));

	size_t requests = max_requests;
	expected_hubs_.clear();
	while(!address_list_.empty() && requests)
	{
		const address4 query_hub = address_list_.front();
		address_list_.pop_front();
		if(search_hubs_.find(query_hub.ip) == search_hubs_.end())
		{
			address4 addr_issued;
			if(net_manager.IsDirect())
			{
				addr_issued = net_manager.SelfAddress();
				G2Packet qkr(G2_PACKET_QKR);
				G2Packet::iterator child = qkr.AddPacket(G2_PACKET_RNA);
				child->Write32(addr_issued.ip);
				child->Write16(addr_issued.port);
				net_manager.UdpSend(qkr, query_hub);
			}
			else
			{
				if(net_manager.GetRandomHub(addr_issued))
				{
					G2Packet qkr(G2_PACKET_QKR);
					G2Packet::iterator child = qkr.AddPacket(G2_PACKET_QNA);
					child->Write32(query_hub.ip);
					child->Write16(query_hub.port);
					net_manager.Send(qkr, addr_issued);
				}
				else
					return;
			}
			--requests;
			//std::cout << "Issued for: " << AddrToStr(addr_issued) << " sent: " << AddrToStr(query_hub) << std::endl;
			expected_hubs_[query_hub.ip] = QueryKeyRequest(query_hub, addr_issued);
		}
	}
}

void SearchManager::SendSearchRequests()
{
	const time_t slowPeriod = 2 * 60;
	const time_t maxFastTime = 3 * 60;
	const size_t maxFastResults = 3000;
	
	std::set<uint32> queried_hubs;
	for(Searches::iterator isearch = searches_.begin(); isearch != searches_.end(); ++isearch)
	{
		Search::Ptr p = isearch->second;

		if(!p->Active())
			continue;

		if(Since(p->status_.start_time) > maxFastTime || p->CountResults() > maxFastResults)
		{
		       if(!p->status_.endless)
		       {
			       p->Stop();
			       continue;
		       }
		       else if(Since(p->lastQueryTime_) < slowPeriod)
				continue;
		}

		SearchHubs::iterator ihub = search_hubs_.begin();
		while(ihub != search_hubs_.end() && 
				( ihub->second.try_after >= unsigned(time(0)) || 
				p->queried_hubs_.find(ihub->first) != p->queried_hubs_.end() || 
				queried_hubs.find(ihub->first) != queried_hubs.end() ) )
			++ihub;
		if(ihub != search_hubs_.end())
		{
			//std::cout << "Sending to " << AddrToStr(ihub->second.hub_address) << " return: " << AddrToStr(ihub->second.return_address) << std::endl;
			net_manager.UdpSend(p->BuildQ2(ihub->second.return_address, ihub->second.query_key), ihub->second.hub_address);
			queried_hubs.insert(ihub->first);
			p->queried_hubs_.insert(ihub->first);
		}
		else 
			need_hubs_ = true;

		p->lastQueryTime_ = time(0);
	}
}

void SearchManager::OnHubDisconnected(const address4& addr)
{
	MLock lock(mx_);
	for(SearchHubs::iterator i = search_hubs_.begin(); i != search_hubs_.end();)
	{
		SearchHubs::iterator cur = i++;
		if(i->second.return_address == addr)
			search_hubs_.erase(cur);
	}
}

G2Packet Search::BuildQ2(const address4& addr, uint32 qkey)
{
	G2Packet q2 = BuildQ2();
	
	G2Packet::iterator udp = q2.AddPacket(G2_PACKET_UDP);
	udp->Write32(addr.ip);
	udp->Write16(addr.port);
	udp->Write32(qkey);
	return q2;
}

bool Search::Active() const
{
	return status_.start_time > 0 && status_.stop_time > time(0);
}

void Search::Stop()
{
	status_.stop_time = time(0);
}

void Search::SetEndless(bool endless)
{
	status_.endless = endless;
}

size_t Search::CountResults() const
{
	return results_.size();
}

void SearchManager::OnHubConnected(G2Node* p)
{
	verb.adv << "New neighboring hub connected: " << AddrToStr(p->Address()) << " Sending search requests." << verb.flush;
	MLock lock(mx_);
	for(std::map <GUID, Search::Ptr>::iterator i = searches_.begin(); i != searches_.end(); i++) 
		if(i->second->Active())
			p->Send(i->second->BuildQ2());
	
	
}

void SearchManager::Tic()
{
	MLock lock(mx_);
	if(need_hubs_ && period_qkeys_.Set())
		SendQueryKeyRequests();
	
	if(period_search_.Set())
		SendSearchRequests();
}

bool SearchManager::Remove(ID id)
{
	MLock lock(mx_);
	Searches::iterator i = Find(id);
	if(i != searches_.end()) 
		searches_.erase(i);
	return i != searches_.end();
}

bool SearchManager::Stop(ID id)
{
	MLock lock(mx_);
	Searches::iterator i = Find(id);
	if(i != searches_.end()) 
		i->second->status_.stop_time = time(0);
	return i != searches_.end();
	
}

bool SearchManager::Resume(ID id)
{
	MLock lock(mx_);
	Searches::iterator i = Find(id);
	if(i != searches_.end()) 
	{
		Search::Ptr p = i->second;
		p->status_.start_time = time(0);
		p->status_.stop_time = time(0) + max_search_time;
	} 
	return i != searches_.end();
}

Search::Ptr SearchManager::Create(const srch::Criteria& descr, Search::Type t)
{
	Search::Ptr p = Search::Ptr(new Search);
	p->criteria_ = descr;
	p->id_ = GenID();
	p->guid_ = GenerateGuid();
	p->status_.start_time = time(0);
	p->status_.stop_time = time(0) + max_search_time;
	p->type_ = t;
	
	net_manager.Dispatch(p->BuildQ2(), HUB);
	
	MLock lock(mx_);
	searches_[p->guid_] = p;
	if(search_hubs_.empty())
		SendQueryKeyRequests();
	
	return p;
}

Search::Ptr SearchManager::GetSearch(ID id)
{
	MLock lock(mx_);
	Search::Ptr p;
	Searches::iterator i = Find(id);
	if(i != searches_.end()) 
		p = i->second;
	return p;
}

void SearchManager::OnQueryKey(address4 addr, uint32 key)
{
	MLock lock(mx_);
	if(expected_hubs_.find(addr.ip) == expected_hubs_.end())
		return;

	if(addr.port == 0)
		addr = expected_hubs_[addr.ip].hub_address;

	SearchHubInfo inf;
	inf.query_key = key;
	inf.return_address = expected_hubs_[addr.ip].issued_address;
	inf.hub_address = addr;
	search_hubs_[addr.ip] = inf;
	expected_hubs_.erase(addr.ip);

}

SearchManager::IDList SearchManager::GetIDs()
{
	IDList ids;
	MLock lock(mx_);
	for(Searches::iterator i = searches_.begin(); i != searches_.end(); ++i)
		if(i->second->type_ == Search::USER)
			ids.push_back(i->second->id_);
	return ids;
	
}


void SearchManager::OnQueryAcknowledge(const G2Packet& qa, const address4& sender)
{
	uint32 timestamp = 0;
	GUID search_guid;
	address4 from_address = sender;
	uint32 retry_after = 0;
	
	qa.Read(search_guid.bytes, 16);
	
	MLock lock(mx_);
	Searches::iterator isearch = searches_.find(search_guid);
	if(isearch == searches_.end()) 
		return;
	
	for(G2Packet::const_iterator i = qa.begin(); i != qa.end(); i++) 
	{
		switch(i->Type()) 
		{
			case G2_PACKET_TS: 
				timestamp = i->Read32(); 
				break;
			case G2_PACKET_RA: 
				retry_after = i->PayloadSize() == 4 ? i->Read32() : i->Read16(); 
				break;
			case G2_PACKET_FR:
				from_address.ip = i->Read32();
				from_address.port = i->PayloadSize() == 4 ? 0 : i->Read16(4);
				break;
			case G2_PACKET_D: 
			{
				address4 done_hub(i->Read32(), i->Read16(4));
				//uint16 leaves = i->Read16();
				isearch->second->queried_hubs_.insert(done_hub.ip);
			}
				break;
			case G2_PACKET_S: 
			{
				//address4 search_hub(i->Read32(), i->Read16(4));
				//uint32 ts = i->PayloadSize() == 6 ? 0 : i->Read32();
				//TODO something
			}
				break;
		}
	}
	
	SearchHubs::iterator ihub = search_hubs_.find(from_address.ip);
	if(ihub != search_hubs_.end())
	{
		if(retry_after)
			ihub->second.try_after = time(0) + retry_after + 10;
		//TODO surprise hubcache with fresh hubs
	}
}

SearchManager::Searches::iterator SearchManager::Find(ID id)
{
	Searches::iterator i;
	for(i = searches_.begin(); i != searches_.end(); ++i)
		if(i->second->id_ == id)
			break;
	return i;
}

void SearchManager::OnQueryHit(const G2Packet& qh)
{
	GUID search_guid;
	qh.Read(search_guid.bytes, 16, 1);
	
	MLock lock(mx_);
	Searches::iterator is = searches_.find(search_guid);
	if(is == searches_.end() || !is->second->Active()) 
		return;
	MLock lock_search(is->second->mx_);
	
	std::vector <srch::Hit> hits;
	std::vector <address4> hubs;
	address4 sender_address;
	GUID sender_guid;
	for(G2Packet::const_iterator i = qh.begin(); i != qh.end(); i++) {
		switch (i->Type()) {
			case G2_PACKET_GU: 
				i->Read(sender_guid.bytes, 16); 
				break;
			case G2_PACKET_NA:
				sender_address = address4(i->Read32(), i->Read16(4));
				break;
			case G2_PACKET_V: break; //TODO it
			case G2_PACKET_H: 
			{
				srch::Hit hit;
				for(G2Packet::const_iterator ih = i->begin(); ih != i->end(); ih++) 
				{
					switch (ih->Type()) 
					{
						case G2_PACKET_URN:
							ExtractUrn(*ih, hit.sha1, hit.ttr, hit.md5, hit.ed2k, hit.bp);
							if(!hit.bp.Empty()) 
								DecomposeBP(hit.bp, hit.sha1, hit.ttr);
							break;
						case G2_PACKET_DN: 
							if(!ih->Has(G2_PACKET_SZ)) {
								hit.size = ih->Read32();
								hit.dn = ih->ReadString(4);
							}
							else hit.dn = ih->ReadString();
							break;
						case G2_PACKET_SZ: 
							hit.size = ih->PayloadSize() == 8 ? ih->Read64() : ih->Read32();
							break;
						//TODO other children
					}
				}
		
				int64 min = is->second->criteria_.min;
				int64 max = is->second->criteria_.max;
				if(hit.sha1.Empty() && hit.ttr.Empty() && hit.md5.Empty() && hit.ed2k.Empty() && hit.bp.Empty()) 
					continue;
				
				if((min || max) && (hit.size < min || hit.size > max)) 
					continue;
				
				hit.bp = ComposeBP(hit.sha1, hit.ttr);
		
				hits.push_back(hit);				
			}
			break;
			case G2_PACKET_NH: 
				hubs.push_back(address4(i->Read32(), i->Read16())); 
				break;
			
			//TODO other children
		}
	}
	
	//TODO improve approach
	for(uint i = 0; i < hits.size(); i++) 
	{
		if(ValidateResult(is->second->criteria_, hits[i]) || is->second->type_ == Search::DOWNLOAD)
		{
			srch::Result sr;
			sr.id = is->second->results_.size();
			sr.sender_guid = sender_guid;
			sr.sender_address = sender_address;
			sr.hubs = hubs;
			sr.hit = hits[i];
			is->second->results_.push_back(sr);
		}
	}
}

ID Search::GetID()
{
	return id_;
}

srch::ResultList Search::GetResults()
{
	MLock lock(mx_);
	return results_;
}

srch::Criteria Search::GetCriteria()
{
	MLock lock(mx_);
	return criteria_;
}

srch::Status Search::GetStatus()
{
	MLock lock(mx_);
	return status_;
}

bool Search::Pop(srch::Result& result)
{
	if(!results_.empty())
	{
		result = results_.front();
		results_.pop_front();
		return true;
	}
	else
		return false;
}

bool ValidateResult(const srch::Criteria& criteria, const srch::Hit& hit)
{
	std::string res_dn = ToLower(hit.dn);
	std::string dn = ToLower(criteria.dn);
	std::string::size_type i = 0, j = 0;
	int good = 0, bad = 0;
	while(i < dn.size()) {
		char flag;
		while(i < dn.size() && dn[i] == ' ') i++;
		if(i == dn.size()) break;
		
		if(dn[i] == '-' || dn[i] == '+') {
			flag = dn[i];
			if(++i == dn.size()) break;
		} else flag = '+';
		
		j = i;
		if(dn[i] == '"') {
			if(++i == dn.size()) break;
			while(i < dn.size() && dn[i] != '"') i++;
		}
		else 
			while(i < dn.size() && isalnum(dn[i])) i++;
		
		bool found = res_dn.find(dn.substr(j, i - j)) != std::string::npos;
		if(found && flag == '+') good++;
		if(!found && flag == '-') bad++;
		
		if(i < dn.size() && dn[i] == '"') i++; //closing "
	}
	
	return 2 * good > bad;
}


