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

#ifndef FILE_RECEIVE_BUFFER
#define FILE_RECEIVE_BUFFER

#include <cstddef>

#include "file.hpp"
#include "byterange.hpp"

class FileReceiveBuffer
{
public:
	FileReceiveBuffer(File&, ByteRange);

	void set(File&, ByteRange);
	void put(const char*, std::size_t);
	std::size_t remain() const { return range_.length() - offset_; }

	ByteRange range() const { return range_; }

private:
	File* file_;
	ByteRange range_;
	std::size_t offset_;
};

#endif // FILE_RECEIVE_BUFFER

