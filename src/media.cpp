/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#include "media.hpp"
#include <boost/algorithm/string.hpp>
#include <cstring>
#include <string>

const char* Media::Exts(Media::Type t)
{
	switch(t)
	{
		case video: return extVideo; break;
		case sound: return extSound; break;
	}
	return 0;
}

bool Media::Match(Media::Type t, const std::string& ext)
{
	const std::string lowerExt = boost::to_lower_copy(ext);
	const char* extList = Exts(t);
	return extList != 0 && std::strstr(extList, lowerExt.c_str()) != NULL;
}


