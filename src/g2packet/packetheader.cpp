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

#include "packetheader.hpp"

void G2::ControlByte::Decode(char b)
{
	lengthSize = 	(b & 0xC0) >> 6;
	nameSize = 		((b & 0x38) >> 3) + 1;
	compound = 		b & 0x04;
	bigendian = 		b & 0x02;
}

bool G2::PacketHeader::Decode(const char* p, std::size_t maxSize)
{
	if(maxSize ==  0)
		return false;

	const char cb = *p;
	int lenLen = (cb & 0xC0) >> 6;
	int nameLen = ((cb & 0x38) >> 3) + 1;
	compound = (cb & 0x04);
	bigEndian = (cb & 0x02);
	
	headerSize = 1 + lenLen + nameLen;

	if(headerSize > maxSize) 
		return false;
	
	dataSize = 0;
	memcpy(&dataSize, p + 1, lenLen);

	type = 0;
	
	for(int i = 0; i < nameLen; i++) 
		((char*)(&type))[i] = *(p + 1 + lenLen + i);
	
	return true;
}


