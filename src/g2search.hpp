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

#ifndef G2SEARCH_HPP
#define G2SEARCH_HPP

#include <boost/shared_ptr.hpp>
#include "g2commons.hpp"
#include <queue>
#include <stdexcept>
#include "keygather.hpp"
#include "keykeeper.hpp"
#include <map>
#include <vector>
#include "misc/idgen.hpp"
#include "net.hpp"
#include "misc/period.hpp"

class G2Searcher;
class G2Net;
class Application;

namespace G2 { class Packet; }

class G2Search
{
public:
	typedef boost::shared_ptr<G2Searcher> SearcherPtr;
	typedef std::map<GUID, SearcherPtr> SearchersType;

	class Error: public std::runtime_error
	{
		public:
		Error(const std::string& err): std::runtime_error(err) {}
	};

	template <typename T>
	void DumpSearchers(T p)
	{
		for(SearchersType::iterator i = searchers_.begin();
				i != searchers_.end(); ++i)
			*p++ = i->second;
	}

	G2Search(Application& app);
	void Start();
	SearcherPtr Create(const SearchCriteria& criteria, uint8 rate, bool assignID);
	//void Attach(SearcherPtr pSearcher);
	void Detach(SearcherPtr pSearcher);
	SearcherPtr Get(GUID guid);
	SearcherPtr Get(ID id);
	void OnTimer();
	void OnQKA(const G2::Packet& qka, Net::Endpoint endpoint, Net::Protocol::Type proto);
	void OnQH2(const G2::Packet& qh2, Net::Endpoint endpoint, Net::Protocol::Type proto);

private:
	typedef std::list<SearcherPtr> PendingSearchers;
	typedef std::map<Net::IpAddress, HubWithKey> QueryHubsContainer;

	void SearchRound();
	void GatherRound();
	void RequestMoreKeys();
	void RotateSearches();
	SearchersType::iterator Find(GUID guid);

	Application& app_;

	QueryHubsContainer queryHubs_;
	SearchersType searchers_;
	PendingSearchers pending_;
	KeyGather keyGather_;
	Misc::IDGenerator idgen_;
	int requestKeys_;
	Time::Period periodRounds_;
};

#endif //G2SEARCH_HPP

