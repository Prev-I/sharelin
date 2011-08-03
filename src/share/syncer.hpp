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

#ifndef SHARE_SYNCER_HPP
#define SHARE_SYNCER_HPP

#include <boost/bind.hpp>

#include "../io.hpp"
#include "../directorywalk.hpp"
#include "../filesystem.hpp"

namespace share {

class Storage;

class Syncer
{
public:
	Syncer(ba::io_service&, Storage&);

	template <typename T> void run(T begin, T end)
	{
		dirwalk_.stop();
		dirwalk_.run(begin, end, boost::bind(&Syncer::done, this), FileSystem::predicate::FileSizeAtLeast(1));
	}

	void stop() { dirwalk_.stop(); }

private:
	void done();
	DirectoryWalk dirwalk_;
	Storage& storage_;
};

} //namespace share

#endif //SHARE_SYNCER_HPP

