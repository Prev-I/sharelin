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

#include "commons/io.hpp"
#include <boost/shared_ptr.hpp>
#include "g2types.hpp"
#include <queue>

class G2Searcher;
class G2Net;

class G2Search
{
	typedef boost::shared_ptr<G2Searcher> SearcherPtr;
public:
	G2Search(ba::io_service& io, G2Net& net);
	void Attach(SearcherPtr);
	void Detach(SearcherPtr);
	SearcherPtr Get(GUID guid);
private:
	typedef std::map<GUID, SearcherPtr> SearchersType;
	std::queue <Endpoint> HubsType;

	ba::io_service& io_;
	ba::deadline_timer timer_;
	G2Net& net_;
	SearchersType searchers_;
};

#endif //G2SEARCH_HPP

