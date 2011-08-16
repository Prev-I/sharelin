/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009-2011  Andrey Stroganov <savthe@gmail.com>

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

#ifndef SEARCH_SEARCHERSHOLDER_HPP
#define SEARCH_SEARCHERSHOLDER_HPP

#include <map>

#include "privatesearcher.hpp"
#include "guid.hpp"

namespace srch {

class SearchersHolder
{
public:

	void attach(PrivateSearcher::Ptr p) { searchers_[p->guid()] = p; }
	void detach(Guid g) { searchers_.erase(g); }

	PrivateSearcher::Ptr get(Guid) const;
	PrivateSearcher::Ptr get(Id) const;
	PrivateSearcher::Ptr select() const;

	template <typename C, typename T> void dump(T begin) const 
	{
		for(Container::const_iterator i = searchers_.begin(); i != searchers_.end(); ++i)
			*begin++ = C(i->second);
	}

private:
	typedef std::map<Guid, PrivateSearcher::Ptr> Container;

	Container searchers_;
};

} // namespace srch

#endif // SEARCH_SEARCHERSHOLDER_HPP
