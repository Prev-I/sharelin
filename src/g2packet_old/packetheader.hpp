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

#ifndef PACKETHEADER_HPP
#define PACKETHEADER_HPP

#include "types.hpp"
#include "packettype.hpp"

namespace G2
{
	struct ControlByte
	{
		ControlByte(){};
		ControlByte(char b) { Decode(b); }

		void Decode(char b);
		char Encode() const;
		std::size_t lengthSize;
		std::size_t nameSize;
		bool compound;
		bool bigendian;
	};

	struct PacketHeader 
	{
		bool Decode(const char* p, std::size_t maxSize);
		PacketType::Type type;
		bool compound;
		bool bigEndian;
		uint32 dataSize;
		uint32 headerSize;
	};

	inline char LenLength(int len)
	{
		char lenlen = 0;
		while(len)
		{
			len >>= 8;
			++lenlen;
		}
		return lenlen;
	}

	inline char NameLength(G2::PacketType::Type t)
	{
		return 	((t & 0x000000ff) > 0) + 
		((t & 0x0000ff00) > 0) + 
		((t & 0x00ff0000) > 0) + 
		((t & 0xff000000) > 0) + 
		(((t >> 32) & 0x000000ff) > 0) + 
		(((t >> 32) & 0x0000ff00) > 0) + 
		(((t >> 32) & 0x00ff0000) > 0) + 
		(((t >> 32) & 0xff000000) > 0);
	}
}

#endif //PACKETHEADER_HPP



