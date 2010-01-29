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

#ifndef BINCODEHEX_HPP
#define BINCODEHEX_HPP

#include "common.hpp"

namespace BinCode {

namespace Hex {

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

class Encoder
{
public:
	template <typename IteratorOut>
	void Finish(IteratorOut out) {}
	
	template <typename IteratorOut>
	void Process(char c, IteratorOut out)
	{
		static const char* digits = "0123456789abcdef";
		*out++ = digits[(c & 0xF0) >> 4];
		*out++ = digits[c & 0x0F];
	}
};	

class Decoder
{
public:
	Decoder(): empty_(true), last_(0) {}

	template <typename IteratorOut>
	void Finish(IteratorOut out)
	{
		if(!empty_)
			throw Error("Bad hex string size");
	}

	template <typename IteratorOut>
	void Process(char c, IteratorOut out)
	{
		if(!empty_)	
		{
			const byte b1 = HexByte(last_);
			const byte b2 = HexByte(c);
			*out++ = (b1 << 4) | b2;
		}

		last_ = c;
		empty_ = !empty_;
	}

private:
	bool empty_;
	char last_;
};

} //namespace Hex

} //namespace BinCode

#endif //BINCODEHEX_HPP

