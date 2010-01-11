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
#include "g2packet.hpp"
#include <iostream>
#include <stdexcept>
#include "debug.hpp"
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

namespace g2
{

void ControlByte::Decode(char b)
{
	lengthSize = 	(b & 0xC0) >> 6;
	nameSize = 		((b & 0x38) >> 3) + 1;
	compound = 		b & 0x04;
	bigendian = 		b & 0x02;
}

bool PacketHeader::Decode(const char* p, std::size_t maxSize)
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
	
	/*
	std::cout << "RH: " << NAME_TO_STRING(hd.type) 
		<< " len_len=" << len_len << " name_len=" << name_len 
		<< " comp=" << hd.compound << " ds= " << hd.data_size << " hs= " 
		<< hd.header_size << " sz=" << size << std::endl;
	*/	
	return true;
}

void Packet::Clear()
{
	payload.clear();
	type_ = 0;
	
	packets.clear();
}

Packets::Type Packet::Type() const
{
	return type_;
}

Packet::~Packet()
{
}

int Packet::Set(const char* buf, std::size_t len)
{
	PacketHeader hd;
	if( !hd.Decode(buf, len) || hd.headerSize + hd.dataSize > len) 
		throw Error("Calculated packet size is greater than the given sequence");
	
	type_ = hd.type;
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
		payload.write(buf + offset, buf + posEnd);
		//std::copy(buf + offset, buf + posEnd, std::back_inserter(data_));
	
	return hd.headerSize + hd.dataSize;
}

unsigned int Packet::BuildSizeCache(SizeCache& cache) const 
{
	std::size_t size = 0;

	for(PacketsContainer::const_iterator i = packets.begin(); i != packets.end(); ++i)
		size += i->BuildSizeCache(cache);

	if(!packets.empty() && !payload.empty())
		++size;

	size += payload.size();

	size += LenLength(size);
	size += NameLength(type_);
	++size;

	cache[this] = size;

	return size;
}

Packet::Packet(Packets::Type t):
	type_(t)
{
}

Packet::Packet(Packets::Type type, const char* p, std::size_t size):
	type_(type)
{
	payload.write(p, p + size);
}

void Packet::CopyFrom(const Packet& pk)
{
	payload = pk.payload;
	packets = pk.packets;
	
	type_ = pk.type_;
}

Packet::Packet()
{
}

Packet::Packet(const Packet& pk)
{
	CopyFrom(pk);
}

Packet& Packet::operator=(const Packet& pk)
{
	if(this != &pk) CopyFrom(pk);
	return *this;
}

void Packet::Print(int depth) const
{
	const std::string spaces(depth * 2, ' ');
	
	std::cout << spaces << StaticName::ToString(type_) << "(" << payload.size() << "): ";
	if(!payload.empty())
		::Print(payload.data(), payload.size());
	
	for(PacketsContainer::const_iterator i = packets.begin(); i != packets.end(); i++)
		i->Print(depth + 1);
	
}

}
