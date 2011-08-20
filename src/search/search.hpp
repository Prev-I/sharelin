/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011 Andrey Stroganov <savthe@gmail.com>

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

#ifndef SEARCH_SEARCH_HPP
#define SEARCH_SEARCH_HPP

#include "idgen.hpp"
#include "searchersholder.hpp"
#include "searchersqueue.hpp"
#include "container.hpp"
#include "period.hpp"
#include "../g2packet.hpp"

namespace srch {

class KeyKeeper;
class KeyGather;
class Neighbors;

class Search
{
public:
	Search(Neighbors*, KeyKeeper*, KeyGather*);

	Searcher create(const Criteria&, Initiator);
	void remove(Searcher);
	void tick();
	void done(Guid, ip::Address);
	void hit(const G2::Packet&, ip::Endpoint);

	Searcher get(Guid guid) const { return holder_.get(guid); }
	Searcher get(Id id) const { return holder_.get(id); }
	void dump(Container& c) const { holder_.dump(std::back_inserter(c)); }

private:
	bool localSearch(SearcherPtr);
	bool foreignSearch(SearcherPtr);

	Neighbors* pNeighbors_;
	KeyKeeper* pKeeper_;
	KeyGather* pGather_;

	Misc::IdGenerator idgen_;
	SearchersHolder holder_;
	SearchersQueue queue_;
	util::Period tick_;
};	

} // namespace srch
#endif // SEARCH_SEARCH_HPP

