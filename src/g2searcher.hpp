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
#include <set>
#include "g2types.hpp"
#include <string>
#include "media.hpp"
#include "net.hpp"

class G2Packet;

struct SearchResult
{
};

class G2Searcher
{
public:
	void OnHit(const G2Packet& pk);
	bool Searched(Net::IpAddress ip);

	typedef std::vector<SearchResult> ResultsType;

	enum SearchType {USER, SYSTEM} type;
	SearchCriteria criteria;
	uint8 rate;
	GUID guid;
	ResultsType results;
	ID id;
};

#endif //G2SEARCHER_HPP

