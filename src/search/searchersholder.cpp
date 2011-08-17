/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009-2011 Andrey Stroganov <savthe@gmail.com>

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

#include "searchersholder.hpp"
#include "util.hpp"

namespace srch {

PrivateSearcher::Ptr SearchersHolder::get(Guid g) const
{
	Container::const_iterator i = searchers_.find(g);

	PrivateSearcher::Ptr p;
	if (i != searchers_.end()) p = i->second;

	return p;
}

PrivateSearcher::Ptr SearchersHolder::get(Id id) const
{
	PrivateSearcher::Ptr p;

	for(Container::const_iterator i = searchers_.begin(); !p && i != searchers_.end(); ++i)
		if(i->second->id() == id) p = i->second;

	return p;
}

PrivateSearcher::Ptr SearchersHolder::select() const
{
	PrivateSearcher::Ptr p;

	const std::time_t now = util::now();

	for (Container::const_iterator i = searchers_.begin(); !p && i != searchers_.end(); ++i)
		if (i->second->after() < now) p = i->second;

	return p;
}

} // namespace srch

