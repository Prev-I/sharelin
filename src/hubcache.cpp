/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Sharelin Project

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

#include "misc.h"
#include <fstream>
#include "hubcache.h"
#include "g2node.h"
#include "settings.h"
#include "netmanager.h"
#include "verbose.h"
#include "discovery.h"
extern Settings settings;
extern NetManager net_manager;
extern NodeInfo local_node_info;
extern Discovery discovery;

/*bool HubsCompare(const NodeInfo& h1, const NodeInfo& h2){
	return h1.Time() > h2.Time();
}*/

HubInfo::HubInfo()
{
	p_gate = 0;
	timestamp = 0;
	qkey = 0;
	qtime = 0;
	try_after = 0;
	ordered = 0;
}

bool HubCache::Save()
{
	std::ofstream f("hub_cache");
	if(!f) return false;
	f << "#Sharelin's hub cache." << std::endl;
	f << "#To add hub manually just type it's address and port. Don't add timestamp. For example: 85.30.193.96:6346" << std::endl;
	for(HubSet::iterator i = cache.begin(); i != cache.end(); i++)
		if(i->address)
			f << AddrToStr(i->address) << " " << i->timestamp << "\n";
	return true;
}

bool HubCache::Start()
{
	std::ifstream f("hub_cache");
	
	if(!f) return false;
	
	while(f){
		std::string line;
		getline(f, line);
		line = Trim(line);
		if(line.empty()) continue;
		if(line[0] == '#') continue;
		std::string::size_type pos1 = line.find(":");
		std::string::size_type pos2 = line.find(" ");
		std::string str_ip = line.substr(0, pos1);
		std::string str_port;
		if(pos2 == std::string::npos) {
			str_port = line.substr(pos1+1);
			Add(address4(StrToIp(str_ip), atoi(str_port.c_str())), time(0));
			continue;
		}
		else {
			std::string str_port = line.substr(pos1+1, pos2-pos1-1);
			std::string str_ts = line.substr(pos2+1);
			//assert(str_ts.size() == 4);
			Add(address4(StrToIp(str_ip), atoi(str_port.c_str())), strtoul(str_ts.c_str(),0,10));
		}
			
	}
	
	verb.bas << "Hub cache has " << ToString(cache.size()) << " addresses" << verb.flush;
	
	return true;
}

HubCache::HubCache()
{
	period_save.Set(2 * 60 * 1000); // 2 minutes
}

void HubCache::Add(const address4& addr, uint32 ts)
{
	HubInfo hi;
	hi.address = addr;
	hi.timestamp = ts;
	Add(hi);
}

void HubCache::GatherQueryKeys(bool gather)
{
	MLock lock(mx_cache);
	//if(!gather) 
		//request_qkeys.clear();
	gather_qkeys = gather;
	
}

bool CompareQueryTime(uint32 t1, uint32 t2)
{
	return t1 > t2;
}

void HubCache::Tic()
{
	MLock lock(mx_cache);
	
	if(period_save.Set())
		Save();
	
	const size_t few_hubs = 50;
	if(cache.size() < few_hubs)
		discovery.Gather();
	
	int count;
	
	if(gather_qkeys) {
		HubSet::index<key_qtime>::type::iterator i;
/*		count = 6;
		for(i = get<key_qtime>(cache).begin(); count; count--, i++)
			std::cout << AddrToStr(i->address) << "   " << i->qtime << std::endl;
		
	*/
		i = cache.get<key_qtime>().lower_bound(time(0) - settings.net.qkey_period, CompareQueryTime);
/*		if(i == cache.get<key_qtime>().end()) {
			std::cout << "NOT FOUND" << std::endl;
		}
		else {
			std::cout << "SUGGESTING HUB " << AddrToStr(i->address) << "   WITH QTIME: " << i->qtime << "  DIFF: " << time (0) - i->qtime << std::endl;
		}
*/		
		//make list of queried hubs
		count = 4; //1000 hubs
		for(; i != cache.get<key_qtime>().end() && count; i++) {
			//std::cout << "I: " << AddrToStr(i->address)<< "  " << i->qtime << "   " << time(0) - i->qtime << std::endl;
			assert(i->qtime + settings.net.qkey_period <= uint(time(0)));
			
			if(i->try_after >= uint(time(0))) continue;
			
			if(pending_qkeys.find(i->address) == pending_qkeys.end()) {
				address4 return_address = net_manager.GetReturnAddress();
				if(!return_address.Empty()) {
					G2Packet qkr(G2_PACKET_QKR);
					G2Packet::iterator child = qkr.AddPacket(G2_PACKET_RNA);
					child->Write32(return_address.ip);
					child->Write16(return_address.port);
					net_manager.UdpSend(qkr, i->address);
					pending_qkeys[i->address] = time(0);
					--count;
				}
				else {
					//std::cout << "FIXME: NO RETURN ADDRESS" << std::endl;
					break;
				}
			}
		}
		
		//if(request_qkeys.empty()) gather_keys = false;
	}
	
	//request some qkeys
/*	count = 4; //requests in tic
	while(!request_qkeys.empty() && count) {
		--count;
		//p_sharelin->RequestQueryKey(request_qkeys.front());
		Packet_QKR qkr;
		if(qkr.address = p_sharelin->GetReturnAddress()) {
			p_sharelin->UdpSend(G2Packet(&qkr), request_qkeys.front());
			pending_qkeys[request_qkeys.front()] = time(0);
			request_qkeys.pop_front();
		}
	}
*/	
	std::map<address4, uint32>::iterator it;
	for(it = pending_qkeys.begin(); it != pending_qkeys.end();) {
		if(it->second + 6 < uint(time(0))){
			cache.get<key_address>().erase(it->first);
			std::map<address4, uint32>::iterator it_next = it;
			it_next++;
			pending_qkeys.erase(it);
			it = it_next;
		}
		else it++;
	}
	//if(!pending_qkeys.empty()) std::cout << "PENDING: " << pending_qkeys.size()<< std::endl;
	//delete hubs that are late with qkey
/*	while(!pending_qkeys.empty() && pending_qkeys.begin()->second + 10 < time(0)) {
		cache.get<key_address>().erase(pending_qkeys.begin()->first);
		pending_qkeys.erase(pending_qkeys.begin());
	}
*/	

	
}

void HubCache::GetQueryableHubs(std::list<std::pair<address4, uint32> >& h)
{
	MLock lock(mx_cache);
	HubSet::index_iterator<key_qtime>::type i;
	for(i = cache.get<key_qtime>().begin(); i != cache.get<key_qtime>().end(); i++) {
		if(i->qtime == 0 || i->qtime + settings.net.qkey_period < uint(time(0))) 
			return;
		
		if( (i->qtime + settings.net.qkey_period > uint(time(0))) && (i->try_after < uint(time(0))) ) 
			h.push_back(std::pair<address4, uint32>(i->address, i->qkey));
	}
}

void HubCache::Add(const HubInfo& hi_) 
{
	HubInfo hi = hi_;
	if(hi.address == local_node_info.address || hi.guid == local_node_info.guid) return;
	MLock lock(mx_cache);
	HubSet::index_iterator<key_address>::type i = cache.get<key_address>().find(hi.address);
	if(i != get<key_address>(cache).end()) {
		if(hi.guid && i->guid && (hi.guid != i->guid)) {
			//if it is different hubs
			//cache.replace(i, hi);
		}
		else {
			//update
			if( !hi.guid ) hi.guid = i->guid;
			if( !hi.qkey ) {
				hi.qkey = i->qkey;
				hi.qtime = i->qtime;
				hi.try_after = i->try_after;
			}
			if( !hi.p_gate ) hi.p_gate = i->p_gate;
			if( !hi.timestamp ) hi.timestamp = i->timestamp;
			//if(hi.timestamp < i->timestamp) //TODO IT
			//	verb.Fixme("HubCache: invalid timestamp");
			hi.ordered = i->ordered;
		}
		cache.get<key_address>().replace(i, hi);
	}
	else {
		cache.insert(hi);
	}
	
	if(cache.size() == 10000) cache.erase(cache.begin());
}

int HubCache::Size()
{
	MLock lock(mx_cache);
	return cache.size();
}

void HubCache::GetAllHubs(std::vector<address4>& vec)
{
	MLock lock(mx_cache);
	HubSet::index_iterator<key_timestamp>::type i;
	for(i = cache.get<key_timestamp>().begin(); i != cache.get<key_timestamp>().end(); i++)
		vec.push_back(i->address);
}

void HubCache::GetAllHubs(std::queue<address4>& q)
{
	MLock lock(mx_cache);
	HubSet::index_iterator<key_timestamp>::type i;
	for(i = cache.get<key_timestamp>().begin(); i != cache.get<key_timestamp>().end(); i++)
		q.push(i->address);
}

void HubCache::GetTopHubs(std::vector< std::pair <address4, uint32> >& vec, uint num)
{
	
	MLock lock(mx_cache);
	if(num == 0) num = cache.size();
	num = MIN(num, cache.size());
	HubSet::index_iterator<key_timestamp>::type i;
	uint count = 0;
	for(i = cache.get<key_timestamp>().begin(); i != cache.get<key_timestamp>().end() && count < num; i++, count++)
		vec.push_back(std::pair<address4, uint32>(i->address, i->timestamp));
}
		
uint HubCache::GetWithQkeys(std::vector<HubInfo>& v) {
	assert(v.empty());
	MLock lock(mx_cache);
	HubSet::index_iterator<key_qtime>::type i;
	for(i = cache.get<key_qtime>().begin(); i != cache.get<key_qtime>().end(); i++) {
		if(i->qtime == 0 ) return v.size();
		if( (i->qtime + settings.net.qkey_period > uint(time(0))) && (i->try_after < uint(time(0))) ) 
			v.push_back(*i);
		
	}
	
	return v.size();
}

bool HubCache::GetToQuery(HubInfo& hi)
{
	MLock lock(mx_cache);
	HubSet::index<key_timestamp>::type::iterator i;
	for(i = cache.get<key_timestamp>().begin(); i != cache.get<key_timestamp>().end(); i++) {
		if(i->try_after < uint(time(0))) {
			const_cast<HubInfo&>(*i).try_after = time(0) + 30;
			hi = *i;
			return true;
		}
	}
	return false;
}

/*bool HubCache::Order(address4& addr)
{
	MLock lock(mx_cache);
	//HubSet::index_iterator<key_timestamp>::type i;
	HubSet::index<key_timestamp>::type::iterator i;
	for(i = cache.get<key_timestamp>().begin(); i != cache.get<key_timestamp>().end(); i++) {
		if(i->ordered + 10 * 60 < time(0)) {
			HubInfo hi = *i;
			hi.ordered = time(0);
			cache.get<key_timestamp>().replace(i, hi);
			//i->ordered = time(0);
			addr = i->address;
			return true;
		}
	}
	return false;
		
}*/

void HubCache::RemoveGate(G2Node* p_nd)
{
	MLock lock(mx_cache);

	struct remove_gate {
		void operator() (HubInfo& hi) 
		{
			hi.p_gate = 0;
		}
	};
	
//	std::cout << "REMOVING GATE" << std::endl;
	
	HubSet::index_iterator<key_gate>::type i;
	while( (i = cache.get<key_gate>().find(p_nd)) != cache.get<key_gate>().end()) {
		HubInfo hi = *i;
		hi.p_gate = 0;
		cache.get<key_gate>().replace(i, hi);
	}
}


void HubCache::Update(const address4& addr)
{
	MLock lock(mx_cache);
	HubSet::index_iterator<key_address>::type i = cache.get<key_address>().find(addr);
	if(i != cache.get<key_address>().end()) {
		HubInfo hi = *i;
		//std::cout << "UPDATING: " << time(0) - hi.qtime << std::endl;
		hi.timestamp = time(0);
		cache.get<key_address>().replace(i, hi);
	}
}

void HubCache::UpdateRetryTime(const address4& addr, int tm)
{
	MLock lock(mx_cache);
	HubSet::index_iterator<key_address>::type i = cache.get<key_address>().find(addr);
	if(i != cache.get<key_address>().end()) {
		HubInfo hi = *i;
		hi.try_after = time(0) + tm;
		hi.timestamp = time(0);
		cache.get<key_address>().replace(i, hi);
	}
}

void HubCache::UpdateQueryKey(const address4& addr, uint32 qkey)
{
	MLock lock(mx_cache);
//	if(addr.port == 0) { 
//		std::cout << "FIXME: HubCache::UPdate ADDR: " << AddrToStr(addr) << std::endl;
		//exit(0);
//	}
	
	HubSet::index_iterator<key_address>::type i = cache.get<key_address>().find(addr);
/*	cache.get<key_address>().erase(addr);
	HubInfo hi = *i;
	hi.qkey = qkey;
	hi.qtime = time(0);
	cache.get<key_address>().insert(hi);
*/	
	if(i != cache.get<key_address>().end()) {
		HubInfo hi = *i;
		hi.qkey = qkey;
		hi.qtime = time(0);
		cache.get<key_address>().replace(i, hi);
	}
	
	pending_qkeys.erase(addr);
}

void HubCache::Remove(const address4& addr)
{
	MLock lock(mx_cache);
	verb.dev << "Removing address: " << AddrToStr(addr) << verb.flush;
	cache.get<key_address>().erase(addr);
}

