/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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

#ifndef SEARCH_MANAGER_HPP
#define SEARCH_MANAGER_HPP

#include <list>
#include <stdexcept>
#include <map>
#include <vector>

#include <boost/shared_ptr.hpp>

#include "idgen.hpp"
#include "ip.hpp"
#include "period.hpp"
#include "../g2packet.hpp"
#include "../g2nodeinfo.hpp"
#include "defs.hpp"

namespace srch {

class PrivateSearcher;
class Criteria;

class Manager
{
public:
	typedef boost::shared_ptr<PrivateSearcher> SearcherPtr;
	typedef std::map<Guid, SearcherPtr> SearchersContainer;
	enum Type {USER, AUTO};

	class Error: public std::runtime_error
	{
		public:
		Error(const std::string& err): std::runtime_error(err) {}
	};

	template <typename T>
	void DumpSearchers(T p)
	{
		for(SearchersContainer::iterator i = searchers_.begin();
				i != searchers_.end(); ++i)
			*p++ = i->second;
	}

	Manager();
	void Start();
	SearcherPtr Create(const Criteria& criteria, Type, uint rate = BASE_RATE*BASE_RATE);
	void Detach(SearcherPtr pSearcher);
	SearcherPtr Get(Guid guid);
	SearcherPtr Get(ID id);
	void OnTimer();
	void onPacketQKA(const G2::Packet& qka, ip::Endpoint endpoint, ip::protocol::Type proto);
	void onPacketQH2(const G2::Packet& qh2, ip::Endpoint endpoint, ip::protocol::Type proto);
	void onPacketQA(const G2::Packet& qa, ip::Endpoint endpoint, ip::protocol::Type proto);
	static std::time_t BaseRate() { return BASE_RATE; }
	unsigned CountUserSearches() const;
	void HubConnected(ip::Endpoint);
	void HubDisconnected(ip::Endpoint);

private:
	typedef std::map<ip::Endpoint, std::time_t> NeighborsContainer;

	SearchersContainer::iterator Find(Guid guid);
	SearcherPtr SelectSearcher();
	bool LocalSearch(SearcherPtr);
	bool ForeignSearch(SearcherPtr);
	void DoSearch();
	void NeedMoreKeys();
	void RequestMoreKeys();

	SearchersContainer searchers_;
	Misc::IDGenerator idgen_;
	util::Period periodSearch_;
	util::Period periodQueryKey_;
	NeighborsContainer neighbors_;
	uint needKeys_;
};

} //namespace srch

#endif //SEARCH_MANAGER_HPP

