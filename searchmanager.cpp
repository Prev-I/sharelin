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

extern Settings settings;
extern HubCache hub_cache;
extern NetManager net_manager;

Packet_Q2 Searcher::BuildPacket()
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
	
Packet_Q2 Searcher::BuildPacket(const address4& addr, uint32 qkey)
{
	Packet_Q2 q2 = BuildPacket();
	
	if(addr) q2.udp = addr;
	if(qkey) q2.qkey = qkey;
	
	return q2;
}

void SearchManager::Tic()
{
	MLock lock(mx);
	
	bool need_qkeys = false;
	std::map<address4, int> req_count;
	for(std::map <GUID, Searcher>::iterator i = searches.begin(); i != searches.end(); i++) {
		Searcher& srch = i->second;
		
		if(!srch.status.active) continue;
		
		if(srch.status.time_start + 5 * 60 < time(0)) { //5 min max search
			srch.status.active = false;
			srch.status.time_stop = time(0);
			continue;
		}
				 
		if(srch.query_hubs.empty()) {
			need_qkeys = true;
			continue;
		}
		
		address4 hub_addr = srch.query_hubs.front().first;
		uint32 key = srch.query_hubs.front().second;
		
		if(req_count[hub_addr]++ >= 4) continue;
		
		srch.query_hubs.pop_front();
		srch.queried_hubs.insert(hub_addr);
		
		//std::cout << "RETURN TO: " << AddrToStr(p_sharelin->GetReturnAddress()) << std::endl;
		if(address4 ret_addr = net_manager.GetReturnAddress()) {
			Packet_Q2 pk = srch.BuildPacket(ret_addr, key);
			G2Packet q2(&pk);
			//std::cout << AddrToStr(net_manager.GetReturnAddress()) << std::endl;
			//std::cout << "Q2 TO: " << AddrToStr(hub_addr) << std::endl;
			//q2.Show();
			//std::cout << searches.size() << std::endl;
			net_manager.UdpSend(q2, hub_addr);
		}
		else return;
	}
	
	hub_cache.GatherQueryKeys(need_qkeys);
}

void SearchManager::Remove(const GUID& guid)
{
	MLock lock(mx);
	searches.erase(guid);
}

void SearchManager::Resume(const GUID& guid)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return;
	is->second.status.time_start = time(0);
	is->second.status.time_stop = 0;
	is->second.status.active = true;
}

void SearchManager::Stop(const GUID& guid)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return;
	is->second.status.active = false;
	is->second.status.time_stop = time(0);
}

void SearchManager::GetResults(const GUID& guid, std::vector<SearchResult>& results)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return;
	
	results = is->second.results;
	
}
	
int SearchManager::DumpResults(const GUID& guid, SearchResults& results)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return 0;
	
	results = is->second.results;
	int sz =  is->second.results.size();
	is->second.results.clear();
	return sz;
}

void SearchManager::GetGuids(std::vector<GUID>& vec)
{
	MLock lock(mx);
	for(std::map<GUID, Searcher>::iterator i = searches.begin(); i != searches.end(); i++)
		vec.push_back(i->first);
}

GUID SearchManager::Create(const SearchDescriptor& descr, bool internal)
{
	static uint search_id = 1;
	
	MLock lock(mx);
	Searcher srch;
	srch.guid = GenerateGuid();
	//std::cout << BinToHex(srch.guid.bytes, 16) << std::endl;
	if(internal) srch.id = 0;
	else srch.id = search_id++;
	srch.status.time_start = time(0);
	srch.descriptor = descr;
	srch.status.active = true;
	hub_cache.GetQueryableHubs(srch.query_hubs);
	
	Packet_Q2 pk = srch.BuildPacket();
	G2Packet q2(&pk);
	//q2.Show();
	net_manager.Dispatch(q2, HUB);
	searches[srch.guid] = srch;
	
	//std::cout << "COUNT: " << searches.size() << std::endl;
	return srch.guid;
}

int SearchManager::CountSearches()
{
	MLock lock(mx);
	return searches.size();
}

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
SearchManager::SearchManager()
{
}
	
void SearchManager::OnQueryKey(const address4& addr, uint32 key)
{
	//std::cout << "GOT QUERY KEY " << AddrToStr(addr)<< std::endl;
	//add this hub to every active search
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator i;
	for(i = searches.begin(); i != searches.end(); i++) {
		if(i->second.status.active) {
			if(i->second.queried_hubs.find(addr) == i->second.queried_hubs.end()) {
				i->second.query_hubs.push_back(std::pair<address4, uint32>(addr, key));
				//std::cout << AddrToStr(addr) << "   " << key << std::endl;
			}
		}
	}
}


void SearchManager::OnQueryAcknowledge(const Packet_QA& qa, const address4& sender)
{
//	std::cout << "GOT ACKNOWLEDGE " << std::endl;
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(qa.search_guid);
	if(is == searches.end() || !is->second.status.active) return;
	
	address4 hub_addr = qa.from_address ? qa.from_address : sender;
	is->second.queried_hubs.insert(hub_addr);
	
	for(std::map<address4, uint16>::const_iterator i = qa.done_hubs.begin(); i != qa.done_hubs.end(); i++)
		is->second.queried_hubs.insert(i->first);
	
}

bool SearchManager::GetStatus(const GUID& guid, SearchStatus& stat)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return false;
	stat = is->second.status;
	return true;
}

bool SearchManager::GetDescriptor(const GUID& guid, SearchDescriptor& descr)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return false;
	descr = is->second.descriptor;
	return true;
}

uint SearchManager::GetId(const GUID& guid)
{
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(guid);
	if(is == searches.end()) return 0;
	return is->second.id;
}

bool SearchManager::GuidById(uint id, GUID& guid)
{
	MLock lock(mx);
	for(std::map<GUID, Searcher>::iterator i = searches.begin(); i != searches.end(); i++) {
		if(i->second.id == id) {
			guid = i->first;
			return true;
		}
	}
	return false;
}

void SearchManager::OnQueryHit(const Packet_QH2& qh2)
{
//	std::cout << "GOT QUERY HIT " << std::endl;
	MLock lock(mx);
	std::map<GUID, Searcher>::iterator is = searches.find(qh2.search_guid);
	if(is == searches.end() || !is->second.status.active) return;
	
	SearchResult sr;
	sr.sender_guid = qh2.sender_guid;
	sr.sender_address = qh2.address;
	sr.hubs = qh2.nh;
	sr.vendor = qh2.vendor;
	sr.nick = qh2.nick;
	
	for(std::vector<QueryHit>::const_iterator i = qh2.hits.begin(); i != qh2.hits.end(); i++) {
		int64 min = is->second.descriptor.min;
		int64 max = is->second.descriptor.max;
		if(min || max) {
			int sz = i->size;
			if(sz < min || sz > max) continue;
		}
		sr.hit = *i;
		sr.id = is->second.results.size();
		is->second.results.push_back(sr);
	}
	is->second.status.hits = is->second.results.size();
	
//	std::cout << "RESULTS: " << is->second->CountResults() << std::endl;
	if(is->second.results.size() >= settings.net.max_search_results) {
		is->second.status.time_stop = time(0);
		is->second.status.active = false;
	}
}

void SearchManager::GetSearches(std::set<ID>& ids)
{
	MLock lock(mx);
	for(std::map<GUID, Searcher>::iterator i = searches.begin(); i != searches.end(); i++)
		if(i->second.id) ids.insert(i->second.id);

}

bool SearchManager::GetSearch(ID id, SearchDescriptor* p_descr, SearchStatus* p_status, SearchResults* p_results)
{
	GUID guid;
	if(!GuidById(id, guid)) return false;
	
	MLock lock(mx);
	Searcher& srch = searches[guid];
	if(p_descr) *p_descr = srch.descriptor;
	if(p_status) *p_status = srch.status;
	if(p_results) *p_results = srch.results;
	return true;
}

