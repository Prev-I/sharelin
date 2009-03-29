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
#include "packets.h"
#include "hubcache.h"
#include "g2packet.h"
#include "settings.h"
#include "netmanager.h"
#include "g2node.h"

extern Settings settings;
extern HubCache hub_cache;
extern NetManager net_manager;

Packet_Q2 SearchClient::BuildPacket()
{
	Packet_Q2 q2;
	q2.max = descriptor.max;
	q2.guid = guid;
	q2.min = descriptor.min;
	q2.dn = descriptor.dn;
	q2.urns.sha1 = descriptor.sha1;
	q2.urns.md5 = descriptor.md5;
	q2.urns.bp = descriptor.bp;
	q2.urns.ttr = descriptor.ttr;
	q2.urns.ed2k = descriptor.ed2k;
	return q2;	
}
	
Packet_Q2 SearchClient::BuildPacket(const address4& addr, uint32 qkey)
{
	Packet_Q2 q2 = BuildPacket();
	
	if(addr) q2.udp = addr;
	if(qkey) q2.qkey = qkey;
	
	return q2;
}

void SearchCore::OnHub(G2Node* p)
{
	verb.adv << "New neighboring hub connected: " << AddrToStr(p->Address()) << " Sending search requests." << verb.flush;
	MLock lock(mx_core);
	for(std::map <GUID, SearchClient*>::iterator i = searches.begin(); i != searches.end(); i++) {
		Packet_Q2 pk = i->second->BuildPacket();
		G2Packet q2(&pk);
		p->Send(q2);
	}
	
}

void SearchCore::Tic()
{
	MLock lock(mx_core);
	
	bool need_qkeys = false;
	std::map<address4, int> req_count;
	
	//delete some searches
	for(std::map <GUID, SearchClient*>::iterator i = searches.begin(); i != searches.end();) {
		if(i->second->Test()) i++;
		else {
			i->second->start_time = 0;
			i->second->end_time = 0;
			std::map <GUID, SearchClient*>::iterator i_next = i;
			i_next++;
			searches.erase(i);
			i = i_next;
		}
	}
		
	for(std::map <GUID, SearchClient*>::iterator i = searches.begin(); i != searches.end(); i++) {
		SearchClient* p_client = i->second;
		
//		if(!srch.status.active) continue;
		
//		if(srch.status.time_start + 5 * 60 < time(0)) { //5 min max search
//			srch.status.active = false;
//			srch.status.time_stop = time(0);
//			continue;
//		}
				 
		if(p_client->query_hubs.empty()) {
			need_qkeys = true;
			continue;
		}
		
		address4 hub_addr = p_client->query_hubs.front().first;
		uint32 key = p_client->query_hubs.front().second;
		
		p_client->query_hubs.pop_front();
		p_client->queried_hubs.insert(hub_addr);
		
		if(req_count[hub_addr]++ >= 4) continue;
		
		
		//std::cout << "RETURN TO: " << AddrToStr(p_sharelin->GetReturnAddress()) << std::endl;
		if(address4 ret_addr = net_manager.GetReturnAddress()) {
			Packet_Q2 pk = p_client->BuildPacket(ret_addr, key);
			G2Packet q2(&pk);
			//std::cout << AddrToStr(net_manager.GetReturnAddress()) << std::endl;
//			std::cout << "Q2 TO: " << AddrToStr(hub_addr) << std::endl;
			//q2.Show();
			//std::cout << searches.size() << std::endl;
			net_manager.UdpSend(q2, hub_addr);
		}
		else return;
	}
	
	hub_cache.GatherQueryKeys(need_qkeys);
}

void SearchCore::Detach(SearchClient* p_client)
{
	if(p_client == 0) return;
	MLock lock(mx_core);
	p_client->start_time = 0;
	p_client->end_time = 0;
	searches.erase(p_client->guid);

}

SearchClient::SearchClient()
{
	start_time = 0;
	end_time = 0;
}
	
bool SearchClient::Test()
{
	assert(start_time);
	if(end_time && time(0) > end_time) return false;
	return true;
}


/*void SearchManager::Resume(const GUID& guid)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return;
	is->second.status.time_start = time(0);
	is->second.status.time_stop = 0;
	is->second.status.active = true;
}*/

/*void SearchManager::Stop(const GUID& guid)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return;
	is->second.status.active = false;
	is->second.status.time_stop = time(0);
}*/

/*void SearchManager::GetResults(const GUID& guid, std::vector<SearchResult>& results)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return;
	
	results = is->second.results;
	
}*/
	
/*int SearchManager::DumpResults(const GUID& guid, SearchResults& results)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return 0;
	
	results = is->second.results;
	int sz =  is->second.results.size();
	is->second.results.clear();
	return sz;
}*/

/*std::vector <GUID> SearchManager::Guids()
{
	MLock lock(mx);
	std::vector <GUID>	vec;
	for(std::map<GUID, Searcher>::iterator i = searches.begin(); i != searches.end(); i++)
		vec.push_back(i->first);
	return vec;
}*/

bool SearchCore::Attach(SearchClient* p_client, const SearchDescriptor& descr, time_t duration)
{
	MLock lock(mx_core);
	
	if(p_client->start_time) return false; //already active
	
	p_client->guid = GenerateGuid();
	p_client->descriptor = descr;
	p_client->start_time = time(0);
	p_client->end_time = time(0) + duration;
	
	Packet_Q2 pk = p_client->BuildPacket();
	G2Packet q2(&pk);
	net_manager.Dispatch(q2, HUB);
	searches[p_client->guid] = p_client;
	//TODO error handling
	return true;
	
}

bool SearchManager::Remove(ID id)
{
	MLock lock(mx);
	UserSearch* p_search = Find(id);
	if(p_search) {
		Detach(p_search);
		user_searches.erase(p_search->id);
		delete p_search;
		return true;
	} else return false;
}

bool SearchManager::Stop(ID id)
{
	MLock lock(mx);
	UserSearch* p_search = Find(id);
	if(p_search) {
		Detach(p_search);
		return true;
	} else return false;
}

bool SearchManager::Resume(ID id)
{
	MLock lock(mx);
	UserSearch* p_search = Find(id);
	if(p_search) {
		Attach(p_search, p_search->descriptor, 5 * 60);
		return true;
	} else return false;
}

ID SearchManager::Create(const SearchDescriptor& descr)
{
	static ID id = 1;
	UserSearch* p_us = new UserSearch();
	p_us->id = id++;
	MLock lock(mx);
	user_searches[p_us->id] = p_us;
	
	assert(Attach(p_us, descr, 5 * 60));
	
	return p_us->id;
}

/*int SearchManager::CountSearches()
{
	MLock lock(mx);
	return searches.size();
}*/

/*bool SearchManager::Stat(const GUID& guid, uint32 dur, int hits, int leaves, int hubs, bool active)
{
	MLock lock(mx);
	if(searches.find(guid) == searches.end()) return false;
	
	const Searcher& srch = searches[guid];
	dur = srch.time_stop > 0 ? (srch.time_stop - srch.time_start) : (time(0) - srch.time_start);
	hits = i->second.results.size();
	leaves = 0; //TODO
	hubs = 0; //TODO
	active = srch.active;
	return true;
}
*/
	
void SearchCore::OnQueryKey(const address4& addr, uint32 key)
{
	//std::cout << "GOT QUERY KEY " << AddrToStr(addr)<< std::endl;
	//add this hub to every active search
	MLock lock(mx_core);
	std::map<GUID, SearchClient*>::iterator i;
	for(i = searches.begin(); i != searches.end(); i++) {
		if(i->second->queried_hubs.find(addr) == i->second->queried_hubs.end()) {
			i->second->query_hubs.push_back(std::pair<address4, uint32>(addr, key));
			//std::cout << AddrToStr(addr) << "   " << key << std::endl;
		}
	}
}



void SearchCore::OnQueryAcknowledge(const Packet_QA& qa, const address4& sender)
{
//	std::cout << "GOT ACKNOWLEDGE " << std::endl;
	MLock lock(mx_core);
	std::map<GUID, SearchClient*>::iterator is = searches.find(qa.search_guid);
	if(is == searches.end()) return;
	
	address4 hub_addr = qa.from_address ? qa.from_address : sender;
	is->second->queried_hubs.insert(hub_addr);
	
	for(std::map<address4, uint16>::const_iterator i = qa.done_hubs.begin(); i != qa.done_hubs.end(); i++)
		is->second->queried_hubs.insert(i->first);
	
}

/*bool SearchManager::GetStatus(const GUID& guid, SearchStatus& stat)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return false;
	stat = is->second.status;
	return true;
}*/

/*bool SearchManager::GetDescriptor(const GUID& guid, SearchDescriptor& descr)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return false;
	descr = is->second.descriptor;
	return true;
}*/

/*uint SearchManager::GetId(const GUID& guid)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return 0;
	return is->second.id;
}*/

/*bool SearchManager::GuidById(uint id, GUID& guid)
{
	MLock lock(mx);
	for(std::map<GUID, Searcher>::iterator i = searches.begin(); i != searches.end(); i++) {
		if(i->second.id == id) {
			guid = i->first;
			return true;
		}
	}
	return false;
}*/

std::set <ID> SearchManager::UserSearches()
{
	std::set <ID> ids;
	MLock lock(mx);
	
	for(std::map<ID, UserSearch*>::iterator i = user_searches.begin(); i != user_searches.end(); i++)
		ids.insert(i->first);

	return ids;
}

int SearchManager::CountUserSearches()
{
	MLock lock(mx);
	return user_searches.size();
}

UserSearch* SearchManager::Find(ID id)
{
	std::map<ID, UserSearch*>::iterator i = user_searches.find(id);
	return i == user_searches.end() ? 0 : i->second;
}

void SearchCore::OnQueryHit(const Packet_QH2& qh2)
{
//	std::cout << "GOT QUERY HIT " << std::endl;
	MLock lock(mx_core);
	std::map<GUID, SearchClient*>::iterator is = searches.find(qh2.search_guid);
	if(is == searches.end()) return;
	
	SearchResult sr;
	sr.sender_guid = qh2.sender_guid;
	sr.sender_address = qh2.address;
	sr.hubs = qh2.nh;
	sr.vendor = qh2.vendor;
	sr.nick = qh2.nick;
	
	for(std::vector<QueryHit>::const_iterator i = qh2.hits.begin(); i != qh2.hits.end(); i++) {
		int64 min = is->second->descriptor.min;
		int64 max = is->second->descriptor.max;
		if(i->sha1.IsEmpty() && i->ttr.IsEmpty() && i->md5.IsEmpty() && i->ed2k.IsEmpty() && i->bp.IsEmpty()) 
			continue;
		
		if(min || max) {
			int sz = i->size;
			if(sz < min || sz > max) continue;
		}
		sr.hit = *i;
		//sr.id = is->second.results.size();
		//is->second.results.push_back(sr);
		is->second->OnSearchResult(sr);
	}
	//is->second.status.hits = is->second.results.size();
	
//	std::cout << "RESULTS: " << is->second->CountResults() << std::endl;
/*	if(is->second.results.size() >= settings.net.max_search_results) {
		is->second.status.time_stop = time(0);
		is->second.status.active = false;
	}
	*/
}

/*void SearchManager::GetSearches(std::set<ID>& ids)
{
	MLock lock(mx);
	for(std::map<GUID, Searcher>::iterator i = searches.begin(); i != searches.end(); i++)
		if(i->second.id) ids.insert(i->second.id);
}
*/

void UserSearch::OnSearchResult(const SearchResult& result)
{
	SearchResult r = result;
	r.id = results.size(); //TODO remove id from struct
	results.push_back(r);
}

bool SearchManager::GetUserSearchResult(ID sid, ID rid, SearchResult& search_result)
{
	MLock lock1(mx);
	MLock lock2(mx_core);
	
	std::map<ID, UserSearch*>::iterator i = user_searches.find(sid);
	if(i == user_searches.end()) return false;
	
	UserSearch* p_search = i->second;
	if(rid == 0 || p_search->results.size() <= rid) return false;
	
	search_result = p_search->results[rid];
	
	return true;
}

bool SearchManager::GetUserSearch(ID id, SearchDescriptor* p_descr, SearchStatus* p_status, SearchResults* p_results)
{
	MLock lock1(mx);
	std::map<ID, UserSearch*>::iterator i = user_searches.find(id);
	if(i == user_searches.end()) return false;
	
	UserSearch* p_search = user_searches[id];
	
	MLock lock2(mx_core);
	
	if(p_descr) *p_descr = p_search->descriptor;
	if(p_status) {
		SearchStatus status;
		status.active = p_search->start_time;
		status.hits = p_search->results.size();
		*p_status = status;
	}
	if(p_results) *p_results = p_search->results;
	return true;
}

