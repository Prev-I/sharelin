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

#ifndef SEARCH_SEARCHER_HPP
#define SEARCH_SEARCHER_HPP

#include <stdexcept>

#include <boost/weak_ptr.hpp>

#include "privatesearcher.hpp"

namespace srch {

class Searcher
{
public:
	friend class Manager;

	struct LockError: public std::logic_error
	{
		LockError(): std::logic_error("Couldn't lock searcher") {}
	};

	Searcher() {}
	Searcher(PrivateSearcher::Ptr p): searcher_(p) {}

	void clear() { lock()->clear(); }

	const Id id() 			const { return lock()->id(); }
	const Result& result(Id id) 	const { return lock()->result(id); }
	const Criteria& criteria() 	const { return lock()->criteria(); }
	bool attached() 		const { return !searcher_.expired(); }
	std::size_t count()		const { return lock()->count(); }
	operator bool() 		const { return !searcher_.expired(); }

	template <typename T> void dumpResults(T begin) const { lock()->dumpResults(begin); }

private:
	PrivateSearcher::Ptr lock() const;
	boost::weak_ptr <PrivateSearcher> searcher_;
};


} // namespace srch

#endif // SEARCH_SEARCHER_HPP

