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

#include "filebuffer.hpp"
#include "partialfile.hpp"

namespace fio {

FileBuffer::~FileBuffer()
{
	if(file_) file_->release(this);
}

void FileBuffer::write(const char* s, std::size_t n)
{
	if(range_.empty() || range_.last() < range_.offset() + offset_ + n)
	       throw std::range_error("Requested to write too large chunk");	

	file_ptr()->write(s, n, range_.offset() + offset_);

	offset_ += n;
}

void FileBuffer::read(char* s, std::size_t n)
{
	if(range_.empty() || range_.last() < range_.offset() + offset_ + n)
	       throw std::range_error("Requested to read too large chunk");	

	file_ptr()->read(s, n, range_.offset() + offset_);

	offset_ += n;
}

void FileBuffer::commit(Integrity::Type t)
{
	if(range_.empty())
		throw std::range_error("Range is empty");

	file_ptr()->set_integrity(range_, t);

	range_.reset();
}

void FileBuffer::release()
{
	file_ptr()->release(this);
}

} // namespace fio
