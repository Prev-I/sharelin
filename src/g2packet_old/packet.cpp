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

#include "assert.h"
#include "packet.hpp"
#include <iostream>
#include <stdexcept>
#include <stdio.h>

void Print(const char* s, int len)
{
	for(int i = 0; i < len; i++){
		char c = *(s + i);
		if(isalnum(c)) std::cout << c;
		else 
			printf("(%02X)", (uint8_t)c);
	} 
	std::cout << std::endl;
}

void G2::Packet::Clear()
{
	payload.clear();
	type = 0;
	
	packets.clear();
}

void G2::Packet::Assign(const char* buf, std::size_t len)
{
	Set(buf, len);
}

int G2::Packet::Set(const char* buf, std::size_t len)
{
	PacketHeader hd;
	if( !hd.Decode(buf, len) || hd.headerSize + hd.dataSize > len) 
		throw Error("Calculated packet size is greater than the given sequence");
	
	type = hd.type;
	int offset = hd.headerSize;
	int posEnd = hd.headerSize + hd.dataSize;

	while(offset < posEnd && hd.compound && *(buf + offset)) 
	{
		Packet pk;
		offset += pk.Set(buf + offset, len - offset);
		packets.push_back(pk);
	}
	
	if(offset < posEnd && hd.compound && *(buf + offset) == 0) offset++; //skip zero-byte
	
	payload.clear();
	
	if(offset < posEnd) 
	{
		payload.reserve(posEnd - offset);
		payload.write(buf + offset, buf + posEnd);
		//std::copy(buf + offset, buf + posEnd, std::back_inserter(data_));
	}
	
	return hd.headerSize + hd.dataSize;
}

unsigned int G2::Packet::BuildSizeCache(SizeCache& cache) const 
{
	std::size_t size = 0;

	for(PacketsContainer::const_iterator i = packets.begin(); i != packets.end(); ++i)
		size += i->BuildSizeCache(cache);

	if(!packets.empty() && !payload.empty())
		++size;

	size += payload.size();

	size += LenLength(size);
	size += NameLength(type);
	++size;

	cache[this] = size;

	return size;
}

G2::Packet::Packet(PacketType::Type t):
	type(t)
{
}

G2::Packet::Packet(PacketType::Type type, const char* p, std::size_t size):
	type(type)
{
	payload.write(p, p + size);
}

void G2::Packet::CopyFrom(const Packet& pk)
{
	payload = pk.payload;
	packets = pk.packets;
	
	type = pk.type;
}

G2::Packet::Packet()
{
}

G2::Packet::Packet(const Packet& pk)
{
	CopyFrom(pk);
}

G2::Packet& G2::Packet::operator=(const Packet& pk)
{
	if(this != &pk) CopyFrom(pk);
	return *this;
}

void G2::Packet::Print(int depth) const
{
	const std::string spaces(depth * 2, ' ');
	
	std::cout << spaces << StaticName::ToString(type) << "(" << payload.size() << "): ";
	if(!payload.empty())
		::Print(payload.data(), payload.size());
	
	for(PacketsContainer::const_iterator i = packets.begin(); i != packets.end(); i++)
		i->Print(depth + 1);
	
}

