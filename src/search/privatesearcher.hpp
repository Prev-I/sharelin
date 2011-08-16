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
#include <map>
#include <string>
#include <set>
#include <list>
#include <ctime>

#include <boost/shared_ptr.hpp>

#include "types.hpp"
#include "media.hpp"
#include "ip.hpp"
#include "guid.hpp"
#include "../g2packet.hpp"
#include "defs.hpp"
#include "criteria.hpp"

namespace srch {

class PrivateSearcher
{
public:
	typedef boost::shared_ptr <PrivateSearcher> Ptr;

	PrivateSearcher(const srch::Criteria& criteria, Guid guid, ID id);

	void queried();
	void delay();
	void hit(const G2::Packet& pk, ip::Endpoint from);

	ID id() 			const { return id_; }
	const Criteria& criteria() 	const { return criteria_; }
	std::time_t after() 		const { return after_; }
	std::size_t count() 		const { return results_.size(); }

	const Result& result(ID) const;


	bool Searched(ip::Address);
	bool AddSearched(ip::Address);
	void BuildQuery(G2::Packet& packet, ip::Endpoint endpoint, uint32 qkey);
	void BuildQuery(G2::Packet& packet);
	std::time_t SearchedTime() const { return timestamp_; }
	void SetSearchedTime(std::time_t t) { timestamp_ = t; }

	template <typename OutIter>
	void DumpResults(OutIter i)
	{
		std::copy(results_.begin(), results_.end(), i);
	}

	void ClearResults() { results_.clear(); }


	typedef std::vector<Result> ResultsContainer;
	typedef std::map<ip::Address, std::time_t> HubsContainer;


private:
	Criteria criteria_;
	Guid guid_;
	ID id_;
	std::time_t timestamp_;
	HubsContainer searchedHubs_;
	ResultsContainer results_;
	std::set<Guid> searchedGuids_;
	unsigned int queries_;
	std::time_t after_;
};

} //namespace srch

#endif //PRIVATESEARCHER_HPP

