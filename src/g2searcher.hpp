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

#ifndef G2SEARCHER_HPP
#define G2SEARCHER_HPP

#include <vector>
#include "types.hpp"
#include <map>
#include "g2commons.hpp"
#include <string>
#include "media.hpp"
#include "net.hpp"
#include "time.hpp"
#include <set>
#include <list>

namespace G2 { class Packet; }
	
class G2Searcher
{
public:
	G2Searcher(const SearchCriteria& criteria, uint8 rate, GUID guid, ID id);
	void OnHit(const G2::Packet& pk, Net::Endpoint fromEndpoint);
	bool Searched(Net::IpAddress ip);
	void AddSearched(Net::IpAddress ip);
	void BuildQuery(G2::Packet& packet, Net::Endpoint endpoint, uint32 qkey);
	void BuildQuery(G2::Packet& packet);
	void AddQHub(HubWithKey hub);
	bool GetQHub(HubWithKey& hub);
	void SetRate(uint8 rate);
	SearchCriteria GetCriteria();
	ID GetID();
	uint8 Rate() { return rate_; }
	std::size_t CountResults() { return results_.size(); }

	template <typename OutIter>
	void DumpResults(OutIter i)
	{
		std::copy(results_.begin(), results_.end(), i);
	}


	typedef std::vector<SearchResult> ResultsContainer;
	typedef std::map<Net::IpAddress, std::time_t> HubsContainer;
	typedef std::set<Net::Endpoint> NodesContainer;
	typedef std::list <HubWithKey> QueryHubsContainer;


private:
	SearchCriteria criteria_;
	uint8 rate_;
	GUID guid_;
	ID id_;
	HubsContainer searchedHubs_;
	NodesContainer searchedNodes_;
	QueryHubsContainer queryHubs_;
	ResultsContainer results_;
};

#endif //G2SEARCHER_HPP

