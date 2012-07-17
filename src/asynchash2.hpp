/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov <savthe@gmail.com>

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

#ifndef ASYNCHASH2_HPP
#define ASYNCHASH2_HPP

#include <boost/function.hpp>
#include <boost/system/error_code.hpp>

#include "io.hpp"
#include "asyncwork.hpp"
#include "hashes.hpp"
#include "byterange.hpp"

class AsyncHash: public AsyncWork
{
public:
	typedef boost::function <void (const boost::system::error_code)> Handler;

	AsyncHash(ba::io_service&);

	void run(const std::string& path, ByteRange range, Hashes::Mask::Type mask, unsigned int rate, Handler handler)
	{
		sha1_.clear();
		ttr_.clear();
		ed2k_.clear();
		md5_.clear();

		path_ = path;
		mask_ = mask;
		rate_ = rate;
		range_ = range;
		handler_ = handler;
		AsyncWork::run();
	}

	Hashes::SHA1 sha1() const { test(); return sha1_; }
	Hashes::TTR ttr() const { test(); return ttr_; }
	Hashes::ED2K ed2k() const { test(); return ed2k_; }
	Hashes::MD5 md5() const { test(); return md5_; }
	unsigned int rate() const { test(); return rate_; }
	ByteRange range() const { test(); return range_; }

private:
	void work();
	void done() 
	{ 
		Handler h;
		h.swap(handler_);
		h(error_); 
	}

	std::string path_;
	ByteRange range_;
	Hashes::Mask::Type mask_;
	Handler handler_;
	unsigned int rate_;

	Hashes::SHA1 sha1_;
	Hashes::TTR ttr_;
	Hashes::ED2K ed2k_;
	Hashes::MD5 md5_;
	boost::system::error_code error_;
};

#endif //ASYNCHASH_HPP

