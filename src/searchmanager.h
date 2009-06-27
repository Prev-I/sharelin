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
#include "hashes.h"
#include <list>
#include "g2packet.h"

class HubCache;
class G2Node;

struct QueryHit{
	bool available;
	uint32 partial;
	uint32 id;
	int64 size;
	byte group;
	//std::vector<Hashes::> urns;
	Hashes::SHA1 sha1;
	Hashes::MD5 md5;
	Hashes::TTR ttr;
	Hashes::ED2K ed2k;
	Hashes::BP bp;
	std::string url;
	std::string dn;
	std::string meta;
	uint16 cached_sources;
	std::string comment;
	QueryHit(): available(false), partial(0), id(0), size(0), group(0){}
};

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
	Hashes::SHA1 sha1;
	Hashes::MD5 md5;
	Hashes::TTR ttr;
	Hashes::ED2K ed2k;
	Hashes::BP bp;
};

struct SearchStatus {
	SearchStatus(): hits(0), leaves(0), hubs(0), active(false) {}
	int hits;
	int leaves;
	int hubs;
	bool active;
};

class SearchClient {
	friend class SearchCore;
	friend class SearchManager;
private:
	std::set <address4> queried_hubs;
	std::list <std::pair<address4, uint32> > query_hubs;
	GUID guid;
	G2Packet BuildPacket();
	G2Packet BuildPacket(const address4& addr, uint32 qkey);
	bool Test();
	time_t start_time;
	time_t end_time;
protected:
	SearchDescriptor descriptor;
	virtual void OnSearchResult(const SearchResult& result) = 0;
public:
	bool SetSearch(const SearchDescriptor& descr);
	SearchClient();

	
};


typedef std::vector<SearchResult> SearchResults;

class UserSearch: public SearchClient {
	friend class SearchManager;
	ID id;
	SearchResults results;
	void OnSearchResult(const SearchResult& result);
};

class SearchCore {
	std::map <GUID, SearchClient*> searches;

protected:
	Mutex mx_core;

public:
	void OnQueryHit(const G2Packet& qh2);
	void OnQueryAcknowledge(const G2Packet& qa, const address4& sender);
	void OnQueryKey(const address4& addr, uint32 key);
	void Tic();
	bool Attach(SearchClient* p_client, const SearchDescriptor& descr, time_t duration);
	void Detach(SearchClient* p_client);
	void OnHub(G2Node* p);
};

class SearchManager: public SearchCore {
	Mutex mx;
	std::map <ID, UserSearch*> user_searches;
	UserSearch* Find(ID id);
public:
	ID CreateUserSearch(const SearchDescriptor& descr);
	std::set <ID> UserSearches();
	int CountUserSearches();
	bool GetUserSearch(ID id, SearchDescriptor* p_descr, SearchStatus* p_status, SearchResults* p_results);
	bool GetUserSearchResult(ID sid, ID rid, SearchResult& search_result);
	ID Create(const SearchDescriptor& descr);
	bool Remove(ID id);
	bool Stop(ID id);
	bool Resume(ID id);
//	GUID Create(const SearchDescriptor& descr, bool internal = false);
	//GUID Create(const SearchDescriptor& descr, SearchClient* p_client);
/*	bool GetStatus(const GUID& guid, SearchStatus& stat);
	bool GetDescriptor(const GUID& guid, SearchDescriptor& descr);
	void GetGuids(std::vector<GUID>& vec);
	void GetResults(const GUID& guid, SearchResults& results);
	void Stop(const GUID& guid);
	SearchManager();
	uint GetId(const GUID& guid);
	bool GuidById(uint id, GUID& guid);
	int DumpResults(const GUID& guid, SearchResults& results);
	int CountSearches();
	void GetSearches(std::set<ID>& ids);
	void Resume(const GUID& guid);
	*/
};


/*typedef std::map<int, std::vector<SearchResult> > SearchResults;
class G2Search {
	Mutex mx;
	//std::vector <SearchResult> results;
	std::list <HubInfo> try_hubs;
	std::vector <HubInfo> searched_hubs;
	std::vector <address4> queried_hubs;
	
	SearchResults results;
	std::map<int, Hashes::Set> groups;

public:
	//address4 GetHub();
	//void AddHub(const address4& address, uint32 searched_time = 0);
	std::string 	str_keywords;
	int64 		max;
	int64 		min;
	Hashes::SHA1 	sha1;
	Hashes::MD5 	md5;
	Hashes::TTR 	ttr;
	Hashes::BP 		bp;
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
	bool GetHashes::es(int grp, Hashes::Set& hashes);
	bool GetFileNames(int grp, std::vector<std::string>& names);
	int64 GetFileSize(int grp);
	
};
	bool UpdateGroup(const Hashes::Set& hs, Hashes::Set& group);
*/

#endif //G2SEARCH_H
