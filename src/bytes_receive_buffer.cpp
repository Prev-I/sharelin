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

#include <stdexcept>

#include "bytes_receive_buffer.hpp"

BytesReceiveBuffer::BytesReceiveBuffer(std::size_t sz): bytes_(sz), offset_(0)
{
}

void BytesReceiveBuffer::set(std::size_t sz)
{
	offset_ = 0;
	bytes_.resize(sz);
}

void BytesReceiveBuffer::put(const char* buf, std::size_t len)
{
	if(offset_ + len > bytes_.size()) throw std::logic_error("BytesReceiveBuffer::put size error");
	std::copy(buf, buf + len, bytes_.begin() + offset_);

	offset_ += len;
}

void BytesReceiveBuffer::put(char c)
{
	if(offset_ == bytes_.size()) throw std::logic_error("BytesReceiveBuffer::put size error");
	bytes_[offset_++] = c;
}


