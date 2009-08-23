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
#include "g2types.h"
#include "hashes.h"
#include <list>
#include <set>
#include <map>
#include "g2packet.h"
#include <boost/shared_ptr.hpp>
#include "period.h"

class G2Node;

namespace srch
{
	struct Hit
	{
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
		Hit(): available(false), partial(0), id(0), size(0), group(0){}
	};
	
	struct Result
	{
		Hit hit;
		GUID sender_guid;
		address4 sender_address;
		std::vector<address4> hubs;
		uint32 vendor;
		std::string nick;
		uint id;
	};
	
	struct Criteria 
	{
		typedef std::set<std::string> FileExtensionsType;
		Criteria(): min(0), max(0) {};
		std::string dn;
		int64 min;
		int64 max;
		FileExtensionsType extensions;
		Hashes::SHA1 sha1;
		Hashes::MD5 md5;
		Hashes::TTR ttr;
		Hashes::ED2K ed2k;
		Hashes::BP bp;
	};
	
	struct Status 
	{
		Status(): hits(0), leaves(0), hubs(0), endless(false) {}
		uint hits;
		uint leaves;
		uint hubs;
		time_t start_time;
		time_t stop_time;
		bool endless;
	};
	
	typedef std::list<Result> ResultList;
}


class Search
{
public:
	friend class SearchManager;
	
	typedef boost::shared_ptr<Search> Ptr;
	enum Type {USER = 1, DOWNLOAD = 2};
	
	Search(): id_(0), type_(USER), lastQueryTime_(0) {}
	bool Pop(srch::Result& result);
	srch::ResultList GetResults();
	srch::Criteria GetCriteria();
	srch::Status GetStatus();
	void SetEndless(bool endless);
	G2Packet BuildQ2();
	G2Packet BuildQ2(const address4& addr, uint32 qkey);
	bool Active() const;
	ID GetID();
	void Stop();
	size_t CountResults() const;
private:
	typedef std::pair<address4, std::string> ResultKey;
	std::set<ResultKey> resultCache_;
	Mutex mx_;
	std::set <uint32> queried_hubs_;
	GUID guid_;
	srch::Criteria criteria_;
	srch::ResultList results_;
	srch::Status status_;
	ID id_;
	Type type_;
	time_t lastQueryTime_;
};

class SearchManager
{
public:
	typedef std::list<ID> IDList;
	SearchManager();
	Search::Ptr Create(const srch::Criteria& criteria, Search::Type t);
	Search::Ptr GetSearch(ID id);
	bool Remove(ID id);
	bool Stop(ID id);
	bool Resume(ID id);
	IDList GetIDs();

	void OnQueryHit(const G2Packet& qh2);
	void OnQueryAcknowledge(const G2Packet& qa, const address4& sender);
	void OnQueryKey(address4 addr, uint32 key);
	void OnHubConnected(G2Node* p);
	void OnHubDisconnected(const address4& addr);
	void Tic();

private:
	struct SearchHubInfo
	{
		SearchHubInfo(): query_key(0), try_after(0) {}
		SearchHubInfo(uint32 qkey, uint32 after): query_key(qkey), try_after(after) {}
		address4 hub_address;
		address4 return_address;
		uint32 query_key;
		uint32 try_after;
	};

	struct QueryKeyRequest
	{
		QueryKeyRequest() {}
		QueryKeyRequest(const address4& hub, const address4& issued):
				hub_address(hub), issued_address(issued) {}
		address4 hub_address;
		address4 issued_address;
	};

	typedef std::map <uint32, SearchHubInfo> SearchHubs;
	typedef std::list<address4> AddrList;
	typedef std::map <GUID, Search::Ptr> Searches;
	typedef std::map <uint32, QueryKeyRequest> ExpectedHubs;
	
	Searches::iterator Find(ID id);
	void SendQueryKeyRequests();
	void SendSearchRequests();

	SearchHubs search_hubs_;
	AddrList address_list_;
	ExpectedHubs expected_hubs_;
	Mutex mx_;
	Searches searches_;
	Period period_qkeys_;
	Period period_search_;
	bool need_hubs_;
};

#endif //G2SEARCH_H
