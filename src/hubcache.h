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

#ifndef HUBCACHE_H
#define HUBCACHE_H
#include <vector>
//#include "rootpacket.h"
#include "thread.h"
#include "g2packet.h"
#include "types.h"
#include <list>
#include <boost/multi_index_container.hpp>
#include <boost/multi_index/member.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include "period.h"
#include <queue>

using boost::multi_index_container;
using namespace boost::multi_index;

/*struct HubInfo {
	NodeInfo info;
	std::vector<NodeInfo> neighbours;
	std::set<address4> reachable_hubs; 
};*/

class G2Node;

struct HubInfo {
	address4 address;
	GUID guid;
	uint32 qkey;
	uint32 qtime;
	uint32 try_after;
	uint32 timestamp;
	G2Node* p_gate;
	uint32 ordered;
	HubInfo();
};

struct key_guid{};
struct key_address{};
struct key_timestamp{};
struct key_qtime{};
struct key_gate{};

typedef multi_index_container<
	HubInfo, indexed_by<
		ordered_non_unique<
			tag<key_gate>, BOOST_MULTI_INDEX_MEMBER(HubInfo, G2Node*, p_gate)>,
		ordered_unique<
			tag<key_address>, BOOST_MULTI_INDEX_MEMBER(HubInfo, address4, address)>,
		ordered_non_unique<
			tag<key_qtime>, BOOST_MULTI_INDEX_MEMBER(HubInfo, uint32, qtime), std::greater<uint32> >,
		ordered_non_unique<
			tag<key_guid>, BOOST_MULTI_INDEX_MEMBER(HubInfo, GUID, guid)>,
		ordered_non_unique<
			tag<key_timestamp>, BOOST_MULTI_INDEX_MEMBER(HubInfo, uint32, timestamp), std::greater<uint32> > >
> HubSet;

class HubCache {
	HubSet cache;
	Mutex mx_cache;
	bool gather_qkeys;
	std::map<address4, uint32> pending_qkeys;
	Period period_save;
//	std::list<address4> request_qkeys;
	
protected:
	bool Save();
	
	
public:
	
	//template <class C> 
	//bool GetTop(HubInfo& hi, std::map<address4, uint32>* excl = 0, uint32 delay = 0);
	
	//template <class C> 
	//void GetTop(std::vector<HubInfo>& hi_vec, const C& lower, std::map<address4, uint32>* excl = 0);
	
/*	template <class C> typename HubSet::index_iterator<C>::type Begin()
	{
		return get<C>(cache).begin();
	}

	template <class C> typename HubSet::index_iterator<C>::type End()
	{
		return get<C>(cache).end();

	}
	*/
	
	void Add(const HubInfo& hi_);
	void Add(const address4& addr, uint32 ts);
	int Size();
	///bool Lookup(HubInfo& hi);
	void RemoveGate(G2Node* p_nd);
	///void RemoveAbsolete(uint32 tm);
	bool GetToQuery(HubInfo& hi);
	HubCache();
	bool Start();
	//bool Order(address4& addr);
	//bool Get(address4& addr, const std::list<address4>& badlist);
	void GetTopHubs(std::vector< std::pair <address4, uint32> >& vec, uint num);
	void GetAllHubs(std::vector<address4>& vec);
	void GetAllHubs(std::queue<address4>& q);
	void Remove(const address4& addr);
	uint GetWithQkeys(std::vector<HubInfo>& v);
	void UpdateQueryKey(const address4& addr, uint32 qkey);
	void Update(const address4& addr);
	void UpdateRetryTime(const address4& addr, int tm);
	void GatherQueryKeys(bool gather);
	void GetQueryableHubs(std::list<std::pair<address4, uint32> >& h);
	void Tic();
};
	
#endif //HUBCACHE_H
