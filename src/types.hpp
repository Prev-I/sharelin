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
typedef uint32 IPv4;
typedef uint64 file_size_t;

const ID INVALID_ID = 0;
const IPv4 INVALID_IP = 0;

struct EndpointV4
{
	EndpointV4(): ip(INVALID_IP), port(0) {}
	EndpointV4(IPv4 i, uint16 p): ip(i), port(p) {}
	bool Empty() const { return ip == INVALID_IP; }
	IPv4 ip;
	uint16 port;
};

struct GUID
{
	GUID() 
	{
		for(int i = 0; i < 16; ++i)
			bytes[i] = 0;
	}

	GUID(const GUID& g)
	{
		Assign(g);
	}

	GUID& operator=(const GUID& g)
	{
		if(&g != this)
			Assign(g);
		return *this;
	}

	GUID(const byte* p)
	{
		for(int i = 0; i < 16; ++i)
			bytes[i] = *(p + i);
	}

	void Assign(const GUID& g)
	{
		for(int i = 0; i < 16; ++i)
			bytes[i] = g.bytes[i];
	}

	bool empty() const 
	{
		return !(
				bytes[0] || bytes[1] || bytes[2] || bytes[3] ||
				bytes[4] || bytes[5] || bytes[6] || bytes[7] ||
				bytes[8] || bytes[9] || bytes[10] || bytes[11] ||
				bytes[12] || bytes[13] || bytes[14] || bytes[15]
			);
	}	

	operator bool() const
	{
		return !empty();
	}

	char bytes[16];
};

struct NodeInfo
{
	EndpointV4 endpoint;
	GUID guid;
	uint32 vendor;
};

bool operator<(const EndpointV4& p1, const EndpointV4& p2);
bool operator==(const EndpointV4& p1, const EndpointV4& p2);
bool operator!=(const EndpointV4& p1, const EndpointV4& p2);

#endif //TYPES_HPP
