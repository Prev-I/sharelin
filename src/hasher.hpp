/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2010  Andrey Stroganov <wieldar@gmail.com>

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

#ifndef HASHER_HPP
#define HASHER_HPP

#include <io.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/function.hpp>
#include "hashes.hpp"
#include "types.hpp"

class Hasher
{
public:
	enum Result {HASHED_OK, NOT_FOUND, BAD_RANGE, UNKNOWN};
	enum Priority {NOW, NORMAL};
	typedef boost::function5<void, const Hashes::SHA1&, 
		const Hashes::MD5&, const Hashes::TTR&, const Hashes::ED2K&, Result> CompletionHandler;

public:
	Hasher(ba::io_service& io): io_(io) {}

	void Add(const std::string& fileName, int64 offset, int64 length, 
			Hashes::Mask::Type hashMask, Priority prior, CompletionHandler handler);

private:

	CompletionHandler handler_;
	ba::io_service& io_;

};

#endif //HASHER_HPP

