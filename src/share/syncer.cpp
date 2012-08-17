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

#include "syncer.hpp"
#include "storage.hpp"
#include "foreach.hpp"
#include "../verb.hpp"

namespace share {

Syncer::Syncer(ba::io_service& io, Storage& storage):
	dirwalk_(io),
	storage_(storage)
{
}

void Syncer::done()
{
	std::set <std::string> found;
	dirwalk_.getItems(std::inserter(found, found.begin()));

	std::vector <WeakInfo> w;
	storage_.dump(std::back_inserter(w));
	std::set <std::string> storing;
	BOOST_FOREACH(WeakInfo i, w) 
		if (!i->partial)
			storing.insert(i->path);

	std::set <std::string> common;
	std::set <std::string> created;
	std::set <std::string> removed;

	std::set_intersection(found.begin(), found.end(), storing.begin(), storing.end(), std::inserter(common, common.begin()));
	std::set_symmetric_difference(common.begin(), common.end(), storing.begin(), storing.end(), std::inserter(removed, removed.begin()));
	std::set_symmetric_difference(common.begin(), common.end(), found.begin(), found.end(), std::inserter(created, created.begin()));

	BOOST_FOREACH (const std::string& s, removed) storage_.remove(storage_.find<tag::path>(s));

	BOOST_FOREACH (const std::string& s, created) storage_.add(s);
}

} //namespace share

