/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2012  Andrey Stroganov <savthe@gmail.com>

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

#ifndef DL_FETCHER_HPP
#define DL_FETCHER_HPP

#include <boost/enable_shared_from_this.hpp>
#include <boost/noncopyable.hpp>

#include "downloaders.hpp"

namespace dl {

class Fetcher: public boost::enable_shared_from_this<Fetcher>, public boost::noncopyable
{
public:
	typedef Downloaders::iterator iterator;
	
	iterator begin() const { return dlrs_.begin(); }
	iterator end() const {return dlrs_.end(); }
	std::size_t size() const { return dlrs_.size(); }
	void insert(Downloader::Ptr p) { dlrs_.insert(p); }
	void erase(Downloader::Ptr p) { dlrs_.erase(p); }
	void clear() { dlrs_.clear(); }

private:
	Downloaders dlrs_;
};

} // namespace dl

#endif // DL_FETCHER_HPP


