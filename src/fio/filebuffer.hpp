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

#ifndef FILEBUFFER_HPP
#define FILEBUFFER_HPP

#include <stdexcept>

#include <boost/noncopyable.hpp>

#include "filerange.hpp"
#include "../filemap.hpp"

namespace fio { 

class PartialFile;

class FileBuffer: public boost::noncopyable
{
public:
	friend class PartialFile;

	struct NotConnected: public std::logic_error
	{
		NotConnected():
			std::logic_error("Buffer is not connected to file")
		{}
	};

	FileBuffer(): file_(0), offset_(0) {}
	virtual ~FileBuffer(); 

	void write(const char*, std::size_t);
	void read(char*, std::size_t);
	void commit(Integrity::Type);
	void release();

private:
	inline PartialFile* file_ptr()
	{
		if(!file_) throw NotConnected();

		return file_;
	}

	PartialFile* file_;
	FileRange range_;
	file_offset_t offset_;
	Integrity::Type integrity_;
};

} // namespace fio

#endif // FILEBUFFER_HPP

