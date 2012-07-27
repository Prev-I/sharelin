/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2010  Andrey Stroganov <savthe@gmail.com>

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

#ifndef ASYNCHASH_HPP
#define ASYNCHASH_HPP

#include <string>

#include <boost/function.hpp>

#include "asynctask.hpp"
#include "hashes.hpp"
#include "types.hpp"
#include "byterange.hpp"

namespace async_hash {

enum {GOOD, FILE_ERROR};

struct Result: public async_task::Result
{
	hash::SHA1 sha1;
	hash::TTR ttr;
	hash::MD5 md5;
	hash::ED2K ed2k;
	ByteRange range;
	std::string path;
	uint rate;
};

class Task: public async_task::Task
{
public:
	typedef boost::function< void(Result) > Handler;
	Task(const std::string& path, hash::Mask::Type m, ByteRange r, Handler h, uint rate = 0):
		path_(path), mask_(m), range_(r), handler_ (h), rate_(rate) 
	{
		result_.range = r;
		result_.path = path;
	}
protected:
	void Run();
	void Complete() { handler_(result_); }

	std::string path_;
	hash::Mask::Type mask_;
	ByteRange range_;
	Handler handler_;
	Result result_;
	uint rate_; //bps
};

} //namespace async_hash

#endif //ASYNCHASH_HPP

