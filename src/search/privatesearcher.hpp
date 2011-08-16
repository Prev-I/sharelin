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

#ifndef SEARCH_PRIVATESEARCHER_HPP 
#define SEARCH_PRIVATESEARCHER_HPP

#include <vector>
#include <set>
#include <ctime>

#include <boost/shared_ptr.hpp>

#include "types.hpp"
#include "ip.hpp"
#include "guid.hpp"
#include "../g2packet.hpp"
#include "defs.hpp"
#include "criteria.hpp"
#include "searchedhubs.hpp"

namespace srch {

class PrivateSearcher
{
public:
	typedef boost::shared_ptr <PrivateSearcher> Ptr;

	PrivateSearcher(const srch::Criteria& criteria, Guid guid, Id id);

	void clear() { results_.clear(); }
	void queried();
	void delay();
	void hit(const G2::Packet& pk, ip::Endpoint from);
	void addSearched(ip::Address);

	Id id() 			const { return id_; }
	Guid guid()			const { return guid_; }
	std::size_t count() 		const { return results_.size(); }
	const Criteria& criteria() 	const { return criteria_; }
	std::time_t after() 		const { return after_; }
	bool searched(ip::Address addr) const { return hubs_.searched(addr); }

	const Result& result(Id) const;
	void buildQuery(G2::Packet& packet, ip::Endpoint endpoint, uint32 qkey) const;
	void buildQuery(G2::Packet& packet) const;

	template <typename T> void dumpResults(T begin) const
	{
		std::copy(results_.begin(), results_.end(), begin);
	}

private:
	typedef std::vector<Result> ResultsContainer;

	Criteria criteria_;
	Guid guid_;
	Id id_;
	SearchedHubs hubs_;
	ResultsContainer results_;
	std::set<Guid> guids_;
	unsigned int queries_;
	std::time_t after_;
};

} //namespace srch

#endif //PRIVATESEARCHER_HPP

