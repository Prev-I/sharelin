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

#ifndef G2SEARCH_H
#define G2SEARCH_H

#include "thread.h"
#include <vector>
#include "types.h"
#include "hash.h"
#include <list>
#include "g2packet.h"
#include "packets.h"

class Sharelin;
class HubCache;
struct SearchResult
{
	QueryHit hit;
	GUID sender_guid;
	address4 sender_address;
	std::vector<address4> hubs;
	uint32 vendor;
	std::string nick;
	int id;
};

typedef std::vector<SearchResult> SearchResults;

struct SearchDescriptor {
	SearchDescriptor(): min(0), max(0) {};
	std::string dn;
	int64 min;
	int64 max;
	HashSHA1 sha1;
	HashMD5 md5;
	HashTTR ttr;
	HashED2K ed2k;
	HashBP bp;
};

struct SearchStatus {
	SearchStatus(): hits(0), leaves(0), hubs(0), active(false), time_stop(0), time_start(0) {}
	int hits;
	int leaves;
	int hubs;
	bool active;
	uint32 time_stop;
	uint32 time_start;
};

struct Searcher {
	Searcher(): id(0) {}
	std::set <address4> queried_hubs;
	std::list <std::pair<address4, uint32> > query_hubs;
	SearchDescriptor descriptor;
	GUID guid;
	std::vector<SearchResult> results;
	Packet_Q2 BuildPacket();
	Packet_Q2 BuildPacket(const address4& addr, uint32 qkey);
	uint id;
	SearchStatus status;
};

typedef std::vector<SearchResult> SearchResults;

class SearchManager {
	Sharelin* p_sharelin;
//	HubCache* p_hubcache;
	Mutex mx;
	std::map <GUID, Searcher> searches;
	
public:
	void OnQueryHit(const Packet_QH2& qh2);
	void OnQueryAcknowledge(const Packet_QA& qa, const address4& sender);
	void OnQueryKey(const address4& addr, uint32 key);
	void Tic();
	GUID Create(const SearchDescriptor& descr, bool internal = false);
	bool GetStatus(const GUID& guid, SearchStatus& stat);
	bool GetDescriptor(const GUID& guid, SearchDescriptor& descr);
	void GetGuids(std::vector<GUID>& vec);
	void GetResults(const GUID& guid, SearchResults& results);
	void Remove(const GUID& guid);
	void Stop(const GUID& guid);
	SearchManager();
	uint GetId(const GUID& guid);
	bool GuidById(uint id, GUID& guid);
	int DumpResults(const GUID& guid, SearchResults& results);
	int CountSearches();
	void GetSearches(std::set<ID>& ids);
	bool GetSearch(ID id, SearchDescriptor* p_descr, SearchStatus* p_status, SearchResults* p_results);
	void Resume(const GUID& guid);
};


/*typedef std::map<int, std::vector<SearchResult> > SearchResults;
class G2Search {
	Mutex mx;
	//std::vector <SearchResult> results;
	std::list <HubInfo> try_hubs;
	std::vector <HubInfo> searched_hubs;
	std::vector <address4> queried_hubs;
	
	SearchResults results;
	std::map<int, HashSet> groups;

public:
	//address4 GetHub();
	//void AddHub(const address4& address, uint32 searched_time = 0);
	std::string 	str_keywords;
	int64 		max;
	int64 		min;
	HashSHA1 	sha1;
	HashMD5 	md5;
	HashTTR 	ttr;
	HashBP 		bp;
	GUID 		guid;
	int id;
	uint32 time_start;
	uint32 time_stop;
	bool active;
	bool mode_auto;

	G2Search();
	G2Packet BuildPacket(const address4& address, uint32 qkey);
//	bool GetToQuery(address4& address, uint32 qkey);
	bool AddToQuery(const address4& addr);
	void AddResult(const SearchResult& res);
	int CountResults() const;
	const SearchResults& GetResults() const;
	bool GetGroupResults(int grp, std::vector<SearchResult>& res);
	bool GetSources(int grp, std::vector<address4>& src);
	bool GetHashes(int grp, HashSet& hashes);
	bool GetFileNames(int grp, std::vector<std::string>& names);
	int64 GetFileSize(int grp);
	
};
	bool UpdateGroup(const HashSet& hs, HashSet& group);
*/

#endif //G2SEARCH_H
