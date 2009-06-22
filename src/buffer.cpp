/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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

#include <stdlib.h>
#include "buffer.h"
#include "misc.h"
#include <algorithm>
Buffer::Buffer()
{
}

void Buffer::Clear()
{
	data.clear();
}
Buffer::Buffer(const Buffer& buf)
{
	data = buf.data;
}

Buffer& Buffer::operator=(const Buffer& buf)
{
	if(&buf != this) data = buf.data;
	return *this;
}

uint Buffer::Size() const
{
	return data.size();
}

void Buffer::Put(const std::string& str)
{
	Put((const byte*)str.c_str(), str.size());
}

void Buffer::Put(const byte* src, uint len)
{
	if(len < 1) throw bad_length();
	data.reserve(data.size() + len);
	std::copy(src, src + len, std::back_inserter(data));
}

void Buffer::Pop(byte* dst, uint len)
{
	if(len > data.size()) throw bad_length();
	
	memcpy(dst, Get(), len);
	Pop(len);
}
void Buffer::Pop(uint len)
{
	if(len > data.size()) throw bad_length();
	data.erase(data.begin(), data.begin() + len);
}

void Buffer::PopString(std::string& s)
{
	if(!data.empty()) s = std::string((char*)Get(), data.size());
	data.clear();
}
const byte* Buffer::Get() const
{
	if(data.empty()) throw bad_length();
	return &data[0];
}

bool Buffer::Uncompress()
{
	uint sz = 100 * 1024;
	byte* uncompressed = new byte[sz];
	bool r = ::Uncompress(uncompressed, sz, Get(), data.size());
	if(r) {
		Clear();
		Put(uncompressed, sz);
	}
	delete[] uncompressed;
	return r;

}

const byte* Buffer::Get(uint pos) const 
{
	if(pos > data.size()) throw bad_length();
	return Get() + pos;
}
bool Buffer::IsEmpty() const
{
	return data.empty();
}
