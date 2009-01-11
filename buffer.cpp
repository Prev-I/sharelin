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
Buffer::Buffer()
{
	p_data = 0;
	size = 0;
}

void Buffer::Clear()
{
	if( p_data ) delete[] p_data;
	p_data = 0;
	size = 0;
}
Buffer::Buffer(const Buffer& buf)
{
	p_data = 0;
	if(buf.p_data) {
		size = buf.size;
		p_data = new byte[size];
		memcpy(p_data, buf.p_data, size);
	}
}

Buffer& Buffer::operator=(const Buffer& buf)
{
	if(&buf == this) return *this;
	if(p_data) delete[] p_data;
	p_data = 0;
	if(buf.p_data) {
		size = buf.size;
		p_data = new byte[size];
		memcpy(p_data, buf.p_data, size);
	}
	return *this;
}

int Buffer::Size() const
{
	return size;
}

void Buffer::Put(const std::string& str)
{
	Put((const byte*)str.c_str(), str.size());
}

void Buffer::Put(const byte* src, int len)
{
	if(len < 1) throw bad_length();
	
	if( p_data ) 
		p_data = (byte*)realloc(p_data, size + len);
	else 
		p_data = new byte[len];
	
	memcpy(p_data + size, src, len);
	
	size += len;
}

void Buffer::Pop(byte* dst, int len)
{
	if(len > size) throw bad_length();
	
	memcpy(dst, p_data, len);
	Pop(len);
/*	size -= len;
	
	byte* p_old = p_data;
	p_data = new byte[size];
	memcpy(p_data, p_old + len, size);
	
	delete[] p_old;*/
}
void Buffer::Pop(int len)
{
	size -= len;
	if(size == 0) {
		delete[] p_data;
		p_data = 0;
	}
	else {
		byte* p_old = p_data;
		p_data = new byte[size];
		memcpy(p_data, p_old + len, size);
		delete[] p_old;
	}
}
void Buffer::PopString(std::string& s)
{
	if(p_data) s = std::string((char*)p_data, Size());
	else s = std::string();
	Clear();
}
const byte* Buffer::Get() const
{
	return p_data;
}

bool Buffer::Uncompress()
{
	uint sz = 100 * 1024;
	byte* uncompressed = new byte[sz];
	bool r = ::Uncompress(uncompressed, sz, p_data, size);
	if(r) {
		Clear();
		Put(uncompressed, sz);
	}
	delete[] uncompressed;
	return r;

}

const byte* Buffer::Get(unsigned int pos) const 
{
	if(pos > size) throw bad_length();
	return p_data + pos;
}
bool Buffer::IsEmpty() const
{
	return p_data == 0;
}

Buffer::~Buffer()
{
	if(p_data) delete[] p_data;
}
