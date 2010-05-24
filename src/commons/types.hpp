/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov <savthe@gmail.com>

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

#ifndef TYPES_HPP
#define TYPES_HPP 

#include <boost/cstdint.hpp>

typedef boost::int8_t int8;
typedef boost::uint8_t uint8;
typedef boost::int16_t int16;
typedef boost::uint16_t uint16;
typedef boost::int32_t int32;
typedef boost::uint32_t uint32;
typedef boost::int64_t int64;
typedef boost::uint64_t uint64;
typedef unsigned int uint;
typedef unsigned char byte;
typedef uint32 vendor_t;
typedef uint32 ID;
typedef uint64 file_offset_t;

const ID INVALID_ID = 0;

struct GUID
{
	GUID();
	GUID(const GUID& g);
	GUID& operator=(const GUID& g);
	GUID(const byte* p);
	void Generate();
	void Assign(const GUID& g);
	bool empty() const; 
	operator bool() const;

	enum {size = 16};

	char bytes[size];
};

class Range
{
public:
	Range(): offset_(0), length_(0) {}
	Range(uint64 off, uint64 len): offset_(off), length_(len) {} 
	void Reset() { Set(0, 0); }
	bool Empty() { return ! (offset_ || length_); }
	void Set(uint64 off, uint64 len)
	{
		offset_ = off;
		length_ = len;
	}
	void SetFL(uint64 first, uint64 last)
	{
		offset_ = first;
		length_ = last - first + 1;
	}

	uint64 Offset() const { return offset_; }
	uint64 Length() const { return length_; }
	uint64 FirstByte() const { return offset_; }
	uint64 LastByte() const { return offset_ + length_ - 1; }

private:
	uint64 offset_;
	uint64 length_;
};

bool operator< (const Range& r1, const Range& r2);
bool operator< (const GUID&, const GUID&);
bool operator== (const GUID&, const GUID&);
bool operator!= (const GUID&, const GUID&);


#endif //TYPES_HPP
