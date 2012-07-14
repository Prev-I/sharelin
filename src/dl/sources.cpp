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

#include <algorithm>

#include "sources.hpp"
#include "downloaders.hpp"
#include "foreach.hpp"

namespace dl {

Sources::Sources(Downloaders& d): downloaders_(d) {}

void Sources::update_cache()
{
	for(Map::iterator i = map_.begin(); i != map_.end(); ++i)
		cache_.push_back(i->first);

	std::random_shuffle(cache_.begin(), cache_.end());
}

void Sources::add(const SourceHost& s)
{
	map_[s.endpoint] = s;
}

void Sources::connect_after(ip::Endpoint e, std::time_t t)
{
	map_[e].connect_after = t;
}

Sources::iterator Sources::suggest()
{
	if(cache_.empty()) update_cache();

	std::set<ip::Endpoint> online;

	foreach(Downloader::Ptr p, downloaders_)
		online.insert(p->endpoint());

	const std::time_t now = std::time(0);

	while(!cache_.empty())
	{
		ip::Endpoint e = cache_.back();
		cache_.pop_back();
		if(online.find(e) != online.end()) continue;

		SourceHost& h = map_[e];
		if(h.connect_after < now)
			return iterator(map_.find(e));
	}

	return end();
}

} // namespace dl
