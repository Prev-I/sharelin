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

extern Settings settings;
extern Verbose verb;
extern Settings settings;
extern HubCache hub_cache;
extern NetManager net_manager;

G2Packet SearchClient::BuildPacket()
{
	G2Packet q2(G2_PACKET_Q2, guid.bytes, 16);
	
	G2Packet::iterator child;
	
	if(descriptor.max || descriptor.min) {
		child = q2.AddPacket(G2_PACKET_SZR);
		child->Write64(descriptor.min);
		child->Write64(descriptor.max);
	}
	
	if(!descriptor.dn.empty())
		q2.AddPacket(G2_PACKET_DN, (const byte*) descriptor.dn.c_str(), descriptor.dn.size());
	
	if(descriptor.bp.Empty() && !descriptor.sha1.Empty()) {
		child = q2.AddPacket(G2_PACKET_URN);
		child->WriteString("sha1");
		child->WriteByte(0);
		child->Write(descriptor.sha1.Get(), Hashes::SHA1::Size());
	}
		
	if(descriptor.bp.Empty() && !descriptor.ttr.Empty()) {
		child = q2.AddPacket(G2_PACKET_URN);
		child->WriteString("ttr");
		child->WriteByte(0);
		child->Write(descriptor.ttr.Get(), Hashes::TTR::Size());
	}
	
	if(!descriptor.md5.Empty()) {
		child = q2.AddPacket(G2_PACKET_URN);
		child->WriteString("md5");
		child->WriteByte(0);
		child->Write(descriptor.md5.Get(), Hashes::MD5::Size());
	}
	
	if(!descriptor.ed2k.Empty()) {
		child = q2.AddPacket(G2_PACKET_URN);
		child->WriteString("ed2k");
		child->WriteByte(0);
		child->Write(descriptor.ed2k.Get(), Hashes::ED2K::Size());
	}
	
	if(!descriptor.bp.Empty()) {
		child = q2.AddPacket(G2_PACKET_URN);
		child->WriteString("bp");
		child->WriteByte(0);
		child->Write(descriptor.bp.Get(), Hashes::BP::Size());
	}
	
	return q2;
}
	
G2Packet SearchClient::BuildPacket(const address4& addr, uint32 qkey)
{
	G2Packet q2 = BuildPacket();
	
	G2Packet::iterator udp = q2.AddPacket(G2_PACKET_UDP);
	
	if(!addr.Empty()) {
		udp->Write32(addr.ip);
		udp->Write16(addr.port);
	}
	
	if(qkey) udp->Write32(qkey);
	
	return q2;
}

void SearchCore::OnHub(G2Node* p)
{
	verb.adv << "New neighboring hub connected: " << AddrToStr(p->Address()) << " Sending search requests." << verb.flush;
	MLock lock(mx_core);
	for(std::map <GUID, SearchClient*>::iterator i = searches.begin(); i != searches.end(); i++) {
		p->Send(i->second->BuildPacket());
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
			//std::cout << AddrToStr(net_manager.GetReturnAddress()) << std::endl;
//			std::cout << "Q2 TO: " << AddrToStr(hub_addr) << std::endl;
			//q2.Show();
			//std::cout << searches.size() << std::endl;
			net_manager.UdpSend(p_client->BuildPacket(ret_addr, key), hub_addr);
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
	
	net_manager.Dispatch(p_client->BuildPacket(), HUB);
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



void SearchCore::OnQueryAcknowledge(const G2Packet& qa, const address4& sender)
{
	uint32 timestamp = 0;
	GUID search_guid;
	address4 from_address = sender;
	uint32 retry_after = 0;
	
	qa.Read(search_guid.bytes, 16);
	
	MLock lock(mx_core);
	std::map<GUID, SearchClient*>::iterator i_search = searches.find(search_guid);
	if(i_search == searches.end()) return;
	
	for(G2Packet::const_iterator i = qa.packets_begin(); i != qa.packets_end(); i++) {
		switch(i->Type()) {
			case G2_PACKET_TS: timestamp = i->Read32(); break;
			case G2_PACKET_RA: 
				retry_after = i->PayloadSize() == 4 ? i->Read32() : i->Read16(); 
				break;
			case G2_PACKET_FR:
				from_address.ip = i->Read32();
				from_address.port = i->PayloadSize() == 4 ? 0 : i->Read16(4);
				break;
			case G2_PACKET_D: {
				address4 done_hub(i->Read32(), i->Read16(4));
				//uint16 leaves = i->Read16();
				i_search->second->queried_hubs.insert(done_hub);
				//TODO something
			}
				break;
			case G2_PACKET_S: {
				//address4 search_hub(i->Read32(), i->Read16(4));
				//uint32 ts = i->PayloadSize() == 6 ? 0 : i->Read32();
				//TODO something
			}
				break;
		}
	}
	
	if(retry_after) 
		hub_cache.UpdateRetryTime(from_address, retry_after);
	else
		hub_cache.Update(from_address);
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

void SearchCore::OnQueryHit(const G2Packet& qh)
{
//	std::cout << "GOT QUERY HIT " << std::endl;
	GUID search_guid;
	qh.Read(search_guid.bytes, 16, 1);
	
	MLock lock(mx_core);
	std::map<GUID, SearchClient*>::iterator is = searches.find(search_guid);
	if(is == searches.end()) return;
	
	std::vector <QueryHit> hits;
	std::vector <address4> hubs;
	address4 sender_address;
	GUID sender_guid;
	for(G2Packet::const_iterator i = qh.packets_begin(); i != qh.packets_end(); i++) {
		switch (i->Type()) {
			case G2_PACKET_GU: i->Read(sender_guid.bytes, 16); break;
			case G2_PACKET_NA:
				sender_address = address4(i->Read32(), i->Read16(4));
				break;
			case G2_PACKET_V: break; //TODO it
			case G2_PACKET_H: {
				QueryHit hit;
				for(G2Packet::const_iterator ih = i->packets_begin(); ih != i->packets_end(); ih++) {
					switch (ih->Type()) {
						case G2_PACKET_URN:
							ExtractUrn(*ih, hit.sha1, hit.ttr, hit.md5, hit.ed2k, hit.bp);
							if(!hit.bp.Empty()) DecomposeBP(hit.bp, hit.sha1, hit.ttr);
							break;
						case G2_PACKET_DN: 
							if(ih->Find(G2_PACKET_SZ) == ih->packets_end()) {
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
		
				int64 min = is->second->descriptor.min;
				int64 max = is->second->descriptor.max;
				if(hit.sha1.Empty() && hit.ttr.Empty() && hit.md5.Empty() && hit.ed2k.Empty() && hit.bp.Empty()) 
					continue;
				
				if((min || max) && (hit.size < min || hit.size > max)) continue;
				
				hit.bp = ComposeBP(hit.sha1, hit.ttr);
		
				hits.push_back(hit);				
			}
				break;
			case G2_PACKET_NH: hubs.push_back(address4(i->Read32(), i->Read16())); break;
			
			//TODO other children
		}
	}
	
	//TODO improve approach
	for(uint i = 0; i < hits.size(); i++) {
		SearchResult sr;
		sr.sender_guid = sender_guid;
		sr.sender_address = sender_address;
		sr.hubs = hubs;
		sr.hit = hits[i];
		is->second->OnSearchResult(sr);
	}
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
	std::string res_dn = ToLower(result.hit.dn);
	std::string dn = ToLower(descriptor.dn); //TODO query language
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
	
	if(2 * good <= bad) return;
	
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
	if(rid >= p_search->results.size() ) return false;
	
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

