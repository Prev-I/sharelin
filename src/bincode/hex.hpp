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

#ifndef HEX_HPP
#define HEX_HPP

#include "bincode.hpp"

namespace BinCode {

typedef unsigned char byte;

inline byte HexByte(char c)
{
	switch(c)
	{
		case '0': return 0;
		case '1': return 1;
		case '2': return 2;
		case '3': return 3;
		case '4': return 4;
		case '5': return 5;
		case '6': return 6;
		case '7': return 7;
		case '8': return 8;
		case '9': return 9;
		case 'a': case 'A': return 10;
		case 'b': case 'B': return 11;
		case 'c': case 'C': return 12;
		case 'd': case 'D': return 13;
		case 'e': case 'E': return 14;
		case 'f': case 'F': return 15;
		default: throw Error("Bad hex digit");
	}
}

class Hex
{
public:
	Hex(): empty(true), last(0) {}

	template <typename IteratorOut>
	void FinishEncode(IteratorOut out)
	{
	}

	template <typename IteratorOut>
	void FinishDecode(IteratorOut out)
	{
		if(!empty)
			throw Error("Bad hex string size");
	}

	template <typename IteratorOut>
	void Encode(char c, IteratorOut out)
	{
		const char digits[] = "0123456789abcdef";
		*out++ = digits[(c & 0xF0) >> 4];
		*out++ = digits[c & 0x0F];
	}

	template <typename IteratorOut>
	void Decode(char c, IteratorOut out)
	{
		if(!empty)	
		{
			const byte b1 = HexByte(last);
			const byte b2 = HexByte(c);
			*out++ = (b1 << 4) | b2;
		}

		last = c;
		empty = !empty;
	}

private:
	bool empty;
	char last;
};

} //namespace BinCode

#endif //HEX_HPP

