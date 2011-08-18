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

#include <stdexcept>
#include <memory>
#include <map>
#include <vector>

#include <boost/shared_ptr.hpp>

#include "idgen.hpp"
#include "ip.hpp"
#include "period.hpp"
#include "../g2packet.hpp"
#include "../g2nodeinfo.hpp"
#include "defs.hpp"
#include "searcher.hpp"
#include "searchersholder.hpp"
#include "searchersqueue.hpp"

namespace srch {

class Search;

class Manager
{
public:
	struct Error: public std::runtime_error
	{
		Error(const std::string& err): std::runtime_error(err) {}
	};

	Manager();
	~Manager();

	Searcher create(const Criteria& criteria, Initiator);
	void detach(Searcher s) { searchers_->detach(s.lock()->guid()); }
	void tick();

	Searcher get(Guid guid) const { return searchers_->get(guid); }
	Searcher get(Id id) const { return searchers_->get(id); }

	void onPacketQKA(const G2::Packet& qka, ip::Endpoint endpoint, ip::protocol::Type proto);
	void onPacketQH2(const G2::Packet& qh2, ip::Endpoint endpoint, ip::protocol::Type proto);
	void onPacketQA(const G2::Packet& qa, ip::Endpoint endpoint, ip::protocol::Type proto);
	void HubConnected(ip::Endpoint);
	void HubDisconnected(ip::Endpoint);

	template <typename T> void dumpSearchers(T p) const
	{
		searchers_->dump<Searcher>(p);
	}

private:
	typedef std::map<ip::Endpoint, std::time_t> NeighborsContainer;

	bool LocalSearch(PrivateSearcher::Ptr);
	bool ForeignSearch(PrivateSearcher::Ptr);
	void DoSearch();
	void NeedMoreKeys();
	void RequestMoreKeys();

	Misc::IdGenerator idgen_;
	util::Period periodSearch_;
	util::Period periodQueryKey_;
	NeighborsContainer neighbors_;
	uint needKeys_;
	SearchersQueue queue_;

	std::auto_ptr <SearchersHolder> searchers_;
	std::auto_ptr <Search> search_;
};

} //namespace srch

#endif //SEARCH_MANAGER_HPP

