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

#ifndef SEARCH_CRITERIA_HPP
#define SEARCH_CRITERIA_HPP

#include <string>
#include <set>

#include "types.hpp"
#include "media.hpp"
#include "hashes.hpp"

namespace srch {

struct Criteria
{
	Criteria(): mediaType(0), minSize(0), maxSize(0) {}
	std::string dn;
	media::Type mediaType;
	uint64 minSize;
	uint64 maxSize;
	Hashes::SHA1 sha1;
	Hashes::TTR ttr;
	Hashes::MD5 md5;
	Hashes::ED2K ed2k;
	std::set <std::string> extensions;
};

} //namespace srch

#endif //SEARCH_CRITERIA_HPP

