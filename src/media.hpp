/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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

#ifndef MEDIA_HPP
#define MEDIA_HPP

#include "staticname.hpp"
#include "types.hpp"

namespace Media
{
	typedef uint64 Type;

	const Type video = StaticName::Encoder <'v', 'i', 'd', 'e', 'o'>::result;
	const Type sound = StaticName::Encoder <'s', 'o', 'u', 'n', 'd'>::result;
	const Type unknown = StaticName::Encoder <'u', 'n', 'k', 'n', 'o', 'w', 'n'>::result;

	const char extVideo[] = "avi mp4 mpg";
	const char extSound[] = "wav mp3 ogg";

	const char* Exts(Type t);

	bool Match(Type t, const std::string& ext);
	Type Resolve(const std::string&);
}

#endif //MEDIA_HPP

