/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#ifndef SHARE_WEAKINFO_HPP
#define SHARE_WEAKINFO_HPP

#include <stdexcept>

#include <boost/weak_ptr.hpp>

#include "infoptr.hpp"

namespace share {

class WeakInfo
{
public:
	friend class Storage;

	struct LockFailedException: public std::logic_error
	{
		LockFailedException(): std::logic_error("Couldn't lock file info") {}
	};

	WeakInfo(InfoPtr pInfo): pInfo_(pInfo) {}
	WeakInfo() {}

	bool expired() const { return pInfo_.expired(); }
	operator bool() const { return !expired(); }
	const FileInfo* operator->() const { return lock().get(); }
	const FileInfo& operator*() const { return *lock().get(); }


protected:
	InfoPtr lock() const
	{
		if (!pInfo_.lock()) throw LockFailedException();

		return pInfo_.lock();
	}

private:
	boost::weak_ptr<FileInfo> pInfo_;
};

} //namespace share

#endif //SHARE_WEAKINFO_HPP
