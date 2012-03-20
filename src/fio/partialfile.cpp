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

#include "partialfile.hpp"
#include "filebuffer.hpp"

namespace fio {

void PartialFile::assign(const std::string& name, Mode mode)
{
	name_ = name;
	mode_ = mode;
}

void PartialFile::read(char* buf, std::size_t len, file_offset_t offset)
{
	file_.read(buf, len, offset);
}

void PartialFile::write(const char* buf, std::size_t len, file_offset_t offset)
{
	file_.write(buf, len, offset);
}

void PartialFile::set_integrity(FileRange r, Integrity::Type i)
{
	map_.ModifyRange(r, i);
}

void PartialFile::release(FileBuffer* p)
{
	const std::size_t n = buffers_.erase(p);
	if(!n) throw FileBuffer::NotConnected();
	p->file_ = 0;
}

} // namespace fio
