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

#ifndef MFSOURCE_HPP
#define MFSOURCE_HPP

#include <boost/shared_ptr.hpp>
#include <string>
#include "mfbase.hpp"

namespace MappedFile
{
class Source: public Base<boost::iostreams::mapped_file_source>
{
public:
	typedef boost::shared_ptr<Source> Ptr;
	Source(const std::string& path);
	
	template <typename T>
	void Read(T i, boost::intmax_t offset, std::size_t size)
	{
		Page(offset, size);
		const std::size_t relativeOffset = offset - Offset();
		std::copy(file_.data() + relativeOffset, file_.data() + relativeOffset + size, i);
	}	
};
}

#endif //MFSOURCE_HPP

