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

#include "misc.h"
#include "assert.h"
#include "g2packet.h"
#include <iostream>

struct Header {
	G2_PACKET type;
	bool compound;
	bool big_endian;
	int32 data_size;
	int32 header_size;
};

void Print(const byte* s, int len)
{
	for(int i = 0; i < len; i++){
		char c = *(s + i);
		if(isalnum(c)) std::cout << c;
		else 
			printf("(%02X)", (uint8_t)c);
	} 
	std::cout << std::endl;
}

bool ReadHeader(const byte* p, int size, Header& hd)
{
	if (size < 1) return false;
	byte cb = *p;
	int len_len = (cb & 0xC0) >> 6;
	int name_len = ((cb & 0x38) >> 3) + 1;
	hd.compound = (cb & 0x04);
	hd.big_endian = (cb & 0x02);
	
	hd.header_size = 1 + len_len + name_len;

	if(hd.header_size > size) return false;
	
	hd.data_size = 0;
	memcpy(&hd.data_size, p + 1, len_len);
	//if(hd.header_size + hd.data_size > size) return false;

	hd.type = 0;
	
	for(int i = 0; i < name_len; i++) 
		((char*)(&hd.type))[i] = *(p + 1 + len_len + i);
	
//	std::cout << "RH: " << NAME_TO_STRING(hd.type) << " len_len=" << len_len << "  name_len=" << name_len << "  comp=" << hd.compound << " ds= " << hd.data_size << " hs= " <<hd.header_size << " sz=" << size<< std::endl;
	
	return true;
}

inline byte LenLength(int len)
{
	return ((len & 0x000000ff)>0) + ((len & 0x0000ff00)>0) + ((len & 0x00ff0000)>0);
}

inline byte NameLength(G2_PACKET t)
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

G2Packet::const_iterator G2Packet::packets_begin() const
{
	const_iterator it;
	it.it_child = children.begin();
	return it;
}

G2Packet::const_iterator G2Packet::packets_end() const
{
	const_iterator it;
	it.it_child = children.end();
	return it;
}

const G2Packet* G2Packet::const_packet_iterator::operator->()
{
	return *it_child;

}

const G2Packet& G2Packet::const_packet_iterator::operator*()
{
	return **it_child;
}

const G2Packet::packet_iterator& G2Packet::packet_iterator::operator++()
{
	++it_child;
	return *this;
}

const G2Packet::packet_iterator G2Packet::packet_iterator::operator++(int)
{
	packet_iterator i = *this;
	++it_child;
	return i;
}

const G2Packet::const_packet_iterator& G2Packet::const_packet_iterator::operator++()
{
	++it_child;
	return *this;
}

int G2Packet::PayloadSize() const
{
	return length;
}

const G2Packet::const_packet_iterator G2Packet::const_packet_iterator::operator++(int)
{
	const_packet_iterator i = *this;
	++it_child;
	return i;
}

void G2Packet::Clear()
{
	if(p_payload) free(p_payload);
	p_payload = 0;
	length = 0;
	reserved = 0;
	type = 0;
	
	for(G2Packets::iterator i = children.begin(); i != children.end(); i++) 
		delete *i;
	
	children.clear();
}

void G2Packet::BadPacket() 
{
	throw bad_packet();
}

const byte* G2Packet::PayloadData() const 
{
	return p_payload;
}

void G2Packet::WriteByte(byte x)
{
	Write(&x, 1);
}

void G2Packet::Write16(uint16 x)
{
	Write((byte*)&x, 2);
}


void G2Packet::Write32(uint32 x)
{
	Write((byte*)&x, 4);
}

void G2Packet::Write64(uint64 x)
{
	Write((byte*)&x, 8);
}

void G2Packet::WriteString(const std::string& str)
{
	Write((const byte*)str.c_str(), str.size());
}

byte G2Packet::ReadByte(uint offset) const
{
	byte x;
	Read(&x, 1, offset);
	return x;
}

uint16 G2Packet::Read16(uint offset) const
{
	uint16 x;;
	Read((byte*)&x, 2, offset);
	return x;
}

uint32 G2Packet::Read32(uint offset) const
{
	uint32 x;;
	Read((byte*)&x, 4, offset);
	return x;
}

uint64 G2Packet::Read64(uint offset) const
{
	uint64 x;;
	Read((byte*)&x, 8, offset);
	return x;
}
	
std::string G2Packet::ReadString(int offset, std::string::size_type len) const
{
	if(len == std::string::npos) len = length - offset;
	std::string s((char*)p_payload + offset, len);
	return s;
}

std::string G2Packet::payload_read_iterator::ReadString(std::string::size_type len)
{
	if(len == std::string::npos) len = BytesLeft();
	std::string s((const char*)p_packet->p_payload + offset, len);
	offset += len;
	return s;
}

uint16 G2Packet::payload_read_iterator::Read16()
{
	uint16 x;
	Read((byte*)&x, 2);
	return x;
}

uint32 G2Packet::payload_read_iterator::Read32()
{
	uint32 x;
	Read((byte*)&x, 4);
	return x;
}

uint64 G2Packet::payload_read_iterator::Read64()
{
	uint64 x;
	Read((byte*)&x, 8);
	return x;
}

byte G2Packet::payload_read_iterator::ReadByte()
{
	byte x;
	Read(&x, 1);
	return x;
}

G2_PACKET G2Packet::Type() const
{
	return type;
}

void G2Packet::Read(byte* buf, uint len, uint offset) const
{
	if(len + offset > length) throw packet_range();
	memcpy(buf, p_payload + offset, len);
}

int G2Packet::CountPackets() const
{
	int count = children.size();
	for(G2Packets::const_iterator i = children.begin(); i != children.end(); i++) 
		count += (*i)->CountPackets();
	return count;

}

G2Packet::~G2Packet()
{
	for(G2Packets::iterator i = children.begin(); i != children.end(); i++) 
		delete *i;
	
	if(p_payload) delete[] p_payload;
//	if(p_header) delete[] p_header;
}

void G2Packet::PackHeader(byte* header_cache, int& packet_count) const
{
	//if(p_header) delete[] p_header;
	
	data_size = length;
	//int header_offset = 1;
	for(G2Packets::const_iterator i = children.begin(); i != children.end(); i++/*, header_offset++*/) {
		const G2Packet& pk = **i;
	//	pk.PackHeader(header_cache + header_offset * 12);
		pk.PackHeader(header_cache, packet_count);
		data_size += pk.header_size + pk.data_size;
	}
	
	if(!children.empty() && p_payload) data_size++; //zero-byte
	
	byte len_len = LenLength(data_size);
	byte name_len = NameLength(type);
	
	byte cb = 0x0;
	cb |= len_len << 6;
	cb |= (name_len - 1) << 3;
	if(!children.empty()) cb |= 0x04;
	
	header_size = 1 + len_len + name_len;
	//p_header = (byte*)malloc(header_size);
	
//	*p_header = cb;
	byte* p_hc = header_cache + packet_count * 12;
	packet_count++;
	*p_hc = cb;
			//header_cache = cb;
	//memcpy(header_cache + 1, (char*)&data_size, len_len);
	memcpy(p_hc + 1, (char*)&data_size, len_len);
	
	byte c;
	for(int i = 0; ( c = ((byte*)(&type))[i] ) && (i < 8); i++)
		p_hc[1 + len_len + i] = c;
	//	header_cache[1 + len_len + i] = c;
//char name[name_len + 1];
//	TypeToStr(type, name);
//	memcpy(p_header + 1 + len_len, name, name_len);
}

void G2Packet::Write(const byte* buf, int len)
{
	if(len + length > reserved) {
		reserved += len + 50;
		p_payload = (byte*)realloc(p_payload, reserved);
	}
	
	memcpy(p_payload + length, buf, len);
	length += len;
}

G2Packet::G2Packet(Buffer& buf)
{
	p_payload = 0;
	reserved = 0;
	length = 0;
	
	Set(buf);
}

int G2Packet::Set(Buffer& buf)
{
	Clear();
	
	try {
		int n = Set(buf.Get(), buf.Size());
		buf.Pop(n);
		return n;
	} 
	catch(bad_packet) {
		//just remove this packet from buffer and pass exception further
		Header hd;
		assert( ReadHeader(buf.Get(), buf.Size(), hd) );
		buf.Pop(hd.header_size + hd.data_size);
		throw bad_packet();
	}
}

G2Packet::G2Packet(const byte* buf, int len)
{
	reserved = 0;
	p_payload = 0;
	length = 0;
	//p_header = 0;
	Set(buf, len);
}

int G2Packet::Set(const byte* buf, int len, bool root)
{
	Header hd;
	
	if( !ReadHeader(buf, len, hd) || hd.header_size + hd.data_size > len) {
		if(root) throw packet_incomplete();
		else throw bad_packet();
	}
	
	type = hd.type;
	
	int offset = hd.header_size;
	
	int pos_end = hd.header_size + hd.data_size;
	while(offset < pos_end && hd.compound && *(buf + offset)) {
		//Header hd_child;
		//if(!ReadHeader(buf + offset, pos_end - offset, hd_child)) throw bad_packet();
		
		G2Packet* p_pk = new G2Packet;
		//offset += p_pk->Set(buf + offset, hd_child.header_size + hd_child.data_size);
		offset += p_pk->Set(buf + offset, len - offset, false);
		children.push_back(p_pk);
		
		//offset += hd_child.header_size + hd_child.data_size;
	}
	
	if(offset < pos_end && hd.compound && *(buf + offset) == 0) offset++; //skip zero-byte
	
	if(p_payload) {
		 delete[] p_payload;
		 p_payload = 0;
	}
	
	if(offset < pos_end) {
		p_payload = (byte*)malloc(pos_end - offset);
		memcpy(p_payload, buf + offset, pos_end - offset);
		length = pos_end - offset;
		reserved = length;
	}
	return hd.header_size + hd.data_size;
}


int G2Packet::Pack(byte** p_pack) const
{
	byte* header_cache = new byte[(1 + CountPackets()) * 12];
	int packet_count = 0;
	PackHeader(header_cache, packet_count);
	packet_count = 0;
	*p_pack = new byte[header_size + data_size];
	//std::cout << Size() << std::endl;
	
	int sz = Pack(*p_pack, header_cache, packet_count);
	delete[] header_cache;
	return sz;
}

int G2Packet::Pack(byte* p_pack, byte* header_cache, int& packet_count) const
{
	int offset = header_size;
	//int header_offset = 1;
	for(G2Packets::const_iterator i = children.begin(); i != children.end(); i++/*, header_offset++*/) 
		offset += (*i)->Pack(p_pack + offset, header_cache, packet_count);
		//offset += (*i)->Pack(p_pack + offset, header_cache + header_offset * 12);
	memcpy(p_pack, header_cache + packet_count * 12, header_size);
	packet_count++;
	
	if(p_payload) {
		if(!children.empty()) p_pack[offset++] = 0;
		memcpy(p_pack + offset, p_payload, length);
	}
	
	return offset + length;
}

int G2Packet::Size() const
{
	int header_size = 1;
	header_size += LenLength(DataSize());
	header_size += NameLength(type);
	
//	std::cout << "Size(" << NAME_TO_STRING(type) << "): " << header_size << " " << DataSize() << " " << header_size + DataSize() << std::endl;
	return header_size + DataSize();
}

int G2Packet::DataSize() const
{
	int data_size = 0;
	
	for(G2Packets::const_iterator i = children.begin(); i != children.end(); i++) 
		data_size += (*i)->Size();
	
	if(!children.empty() && p_payload) data_size++; //zero byte;
	
	data_size += length;
	
	return data_size;
}

void G2Packet::payload_write_iterator::WriteString(const std::string& str)
{
	Write((const byte*)str.c_str(), str.size());
}

void G2Packet::payload_write_iterator::WriteByte(byte x)
{
	Write(&x, 1);
}

void G2Packet::payload_write_iterator::Write16(uint16 x)
{
	Write((byte*)&x, 2);
}

void G2Packet::payload_write_iterator::Write32(uint32 x)
{
	Write((byte*)&x, 4);
}

void G2Packet::payload_write_iterator::Write64(uint64 x)
{
	Write((byte*)&x, 8);
}

int G2Packet::payload_read_iterator::BytesLeft()
{
	return p_packet->length - offset;
}

void G2Packet::payload_write_iterator::Write(const byte* buf, int len)
{
	p_packet->Write(buf, len);
/*	p_packet->p_payload = (byte*)realloc(p_packet->p_payload, offset + len);
	p_packet->length = offset + len;
	memcpy(p_packet->p_payload + offset, buf, len);
	offset += len;*/
}
		
void G2Packet::payload_read_iterator::Read(byte* buf, uint len)
{
	if(len + offset > p_packet->length) throw bad_packet();
	memcpy(buf, p_packet->p_payload + offset, len);
	offset += len;
}

G2Packet::iterator G2Packet::AddPacket(G2_PACKET t, const byte* buf, int len)
{
	G2Packet* p = new G2Packet(t, buf, len);
	return iterator(children.insert(children.end(), p));
}

G2Packet::iterator G2Packet::AddPacket(G2_PACKET t)
{
	G2Packet* p = new G2Packet(t);
	return iterator(children.insert(children.end(), p));
}

G2Packet::iterator G2Packet::AddPacket(const G2Packet& pk)
{
	return iterator(children.insert(children.end(), new G2Packet(pk)));
}

G2Packet::iterator G2Packet::AddPacket(G2_PACKET t, uint64 x, int len)
{
	return AddPacket(t, (byte*)&x, len);
}

G2Packet::iterator G2Packet::AddPacket(G2_PACKET t, const std::string& str)
{
	return AddPacket(t, (const byte*)str.c_str(), str.size());
}

G2Packet::packet_iterator::packet_iterator(const G2Packets::iterator& i)
{
	it_child = i;
}

G2Packet::G2Packet(G2_PACKET t, const byte* buf, int len)
{
	reserved = 0;
	p_payload = (byte*)malloc(len);
	memcpy(p_payload, buf, len);
	
	length = len;
	
	type = t;
}

byte& G2Packet::operator[](unsigned int index)
{
	if(index >= length) throw packet_range();
	return p_payload[index];
}

const byte& G2Packet::operator[](unsigned int index) const
{
	if(index >= length) throw packet_range();
	return p_payload[index];
}

G2Packet::G2Packet(G2_PACKET t)
{
	reserved = 0;
	p_payload = 0;
	length = 0;
	type = t;
}

void G2Packet::CopyFrom(const G2Packet& pk)
{
	//global_count++;
	if(pk.p_payload == 0 && p_payload) {
		 delete[] p_payload;
		 p_payload = 0;
		 length = 0;
		 reserved = 0;
	}
	
	if(pk.p_payload) {
		p_payload = (byte*)realloc(p_payload, pk.length);
		length = pk.length;
		reserved = length;
		memcpy(p_payload, pk.p_payload, length);
	}
	
	for(G2Packets::iterator i = children.begin(); i != children.end(); i++)
		delete[] *i;
	
	children.clear();
	
	for(G2Packets::const_iterator i = pk.children.begin(); i != pk.children.end(); i++)
		children.push_back(new G2Packet(**i));
	
	type = pk.type;
}

G2Packet::G2Packet()
{
	reserved = 0;
	p_payload = 0;
	length = 0;
}

G2Packet::G2Packet(const G2Packet& pk)
{
	reserved = 0;
	p_payload = 0;
	length = 0;
	CopyFrom(pk);
}

G2Packet& G2Packet::operator=(const G2Packet& pk)
{
	if(this != &pk) CopyFrom(pk);
	return *this;
}

G2Packet::payload_read_iterator G2Packet::payload_begin() const
{
	payload_read_iterator pld(this);
	return pld;
}

G2Packet::payload_iterator G2Packet::payload_begin()
{
	payload_iterator pld(this);
	return pld;
}


G2Packet::packet_iterator G2Packet::packets_begin()
{
	packet_iterator it;
	it.it_child = children.begin();
	return it;
}

G2Packet::packet_iterator G2Packet::packets_end()
{
	packet_iterator it;
	it.it_child = children.end();
	return it;
}

G2Packet::packet_iterator::packet_iterator()
{
}

G2Packet::const_iterator G2Packet::Find(G2_PACKET t) const
{
	const_iterator i;
	for(i = packets_begin(); i != packets_end() && i->Type() != t; i++);
	return i;
}

G2Packet::iterator G2Packet::Find(G2_PACKET t)
{
	iterator i;
	for(i = packets_begin(); i != packets_end() && i->Type() != t; i++);
	return i;
}

G2Packet::packet_iterator::packet_iterator(const G2Packet::packet_iterator& it)
{
	it_child = it.it_child;
}

G2Packet::packet_iterator& G2Packet::packet_iterator::operator=(const G2Packet::packet_iterator& it)
{
	if(this != &it) it_child = it.it_child;
	return *this;
}

bool operator!=(const G2Packet::const_iterator& it1, const G2Packet::const_iterator& it2)
{
	return !(it1 == it2);
}

bool operator==(const G2Packet::const_iterator& it1, const G2Packet::const_iterator& it2)
{
	return it1.it_child == it2.it_child;
}

bool operator!=(const G2Packet::iterator& it1, const G2Packet::iterator& it2)
{
	return !(it1 == it2);
}

bool operator==(const G2Packet::iterator& it1, const G2Packet::iterator& it2)
{
	return it1.it_child == it2.it_child;
}

G2Packet* G2Packet::packet_iterator::operator->()
{
	return *it_child;
}

G2Packet& G2Packet::packet_iterator::operator*()
{
	return **it_child;
}

void G2Packet::Print(int deep) const
{
	const std::string spaces(deep * 2, ' ');
	
	std::cout << spaces << NAME_TO_STRING(type) << "(" << length << "): ";
	::Print(p_payload, length);
	
	for(G2Packet::const_iterator i = packets_begin(); i != packets_end(); i++)
		i->Print(deep + 1);
	
}

uint64 STRING_TO_NAME(const std::string& str)
{
	assert(str.size() <= 8);
	
	uint64 x = 0;
	
	for(uint i = 0; i < str.size(); i++) 
		((char*)(&x))[i] = unsigned(str[i]);
	
	return x;
}

std::string NAME_TO_STRING(uint64 nm)
{
	char c;
	std::string s;
	
	for(int i = 0; ( c = ((char*)(&nm))[i] ) && (i < 8); i++)
		s += c;
	
	return s;
}

