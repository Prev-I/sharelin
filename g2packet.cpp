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

G2_PACKET G2Packet::Type() const
{
	return type;
}

int ReadPacket(const byte* p, int size, G2Packet* p_packet)
{
	G2Header header;
	if(ReadHeader(p, size, header) == 0) throw bad_packet();
	int i = header.size;
	assert(p);
	//if( !p ) {throw bad_packet();}
/*	std::cout << "type: " << PacketName(header.type) << std::endl;
	std::cout << "compound: " << header.compound << std::endl;
	std::cout << "big_endian: " << header.big_endian << std::endl;
	std::cout << "header_size: " << header.size << std::endl;
	std::cout << "payload_size: " << header.payload_length << std::endl;
	std::cout << "packet_size: " << header.packet_size << std::endl;
*/	
	if(header.packet_size > size) {
		throw bad_packet(std::string((const char*)p, size));}
	
	p_packet->SetType(header.type);
	
	if(header.compound && i < size) {
		do{
			//G2Packet* p = new G2Packet;
			//assert(size - i > 0);
			i += ReadPacket(p + i, size - i, p_packet->PutChild(G2Packet()));
		}while(i < header.packet_size && p[i]);
		
		if(i < header.packet_size && p[i] == 0) i++;
		
		if(i == header.packet_size) return header.packet_size;
	}
	if(header.packet_size - i < 0) throw bad_packet();
	p_packet->Write(p + i, header.packet_size - i);
	return header.packet_size;
}
void G2Packet::WriteString(const std::string& s)
{
	Write((const byte*)s.c_str(), s.size());
}

G2Packet::G2Packet(const byte* p, int size){
	p_data = 0;
	data_size = 0;
	pos = 0;
	::ReadPacket(p, size, this);
}

const byte* ReadHeader(const byte* p, int size, G2Header& header)
{
	if(size < 1) return 0;
	header.compound = false;
	header.big_endian = false;
	byte cb = *p;
	p++;
	byte len_len = (cb & 0xC0) >> 6;
	byte name_len = ((cb & 0x38) >> 3) + 1;
	header.compound = (cb & 0x04);
	header.big_endian = (cb & 0x02);
	
	if(len_len + 1 + name_len > size) return 0;
	uint32 len = 0;
	memcpy(&len, p, len_len);
	header.size = 1 + len_len + name_len;
	header.packet_size = 1 + len_len + name_len + len;
	header.payload_length = len;
	p += len_len;
	
	char* p_name = new char[name_len + 1];
	memcpy(p_name, p, name_len);
	p_name[name_len] = 0;
	header.type = StrToType(p_name);
	delete[] p_name;
	p += name_len;
	
	return p;
	
	
}

void G2Packet::SetType(G2_PACKET t)
{
	type = t;
}

G2Packet* G2Packet::Child(G2_PACKET t) const{
	for(int i = 0; i < children.size(); i++)
		if(children[i]->type == t) return children[i];
	return 0;

}

G2Packet* G2Packet::GetChild(G2_PACKET t) const{
	G2Packet* p = Child(t);
	if(!p)	throw bad_packet();
	return p;
}

uint64 G2Packet::Read64() const
{
	uint64 x;
	Read((byte*)&x, 8);
	return x;
}

uint32 G2Packet::Read32() const
{
	uint32 x;
	Read((byte*)&x, 4);
	return x;
	
}

uint16 G2Packet::Read16() const
{
	uint16 x;
	Read((byte*)&x, 2);
	return x;
}

byte G2Packet::ReadByte() const
{
	byte x;
	Read(&x, 1);
	return x;
}

void G2Packet::Read(byte* dest, int len) const
{
	if(data_size < len + pos) throw bad_packet();
	memcpy(dest, p_data + pos, len);
	//value.erase(0, len);
	pos += len;
}

void G2Packet::WriteByte(byte b)
{
	Write((byte*)&b, 1);//value += std::string(1, (char)b);
	//pos++;
}

void G2Packet::Write16(uint16 n)
{
	Write((byte*)&n, 2);
	//pos += 2;
}

void G2Packet::Write32(uint32 n)
{
	Write((byte*)&n, 4);
	//pos += 4;
}

void G2Packet::Write64(uint64 n)
{
	Write((byte*)&n, 8);
	//pos += 8;
}

void G2Packet::Write(const byte* src, int len)
{
	if(p_data) 
		p_data = (byte*)realloc(p_data, data_size + len);
	else 
		p_data = new byte[len];
	memcpy(p_data + data_size, src, len);
	data_size += len;
	
}

int G2Packet::Size() const{
	return data_size;
}

int G2Packet::BytesLeft() const
{
	return Size() - pos;
}

const byte* G2Packet::Payload() const
{
	return p_data;
}

G2Packet::G2Packet(G2_PACKET t){
	type = t;
	pos = 0;
	p_data = 0;
	data_size = 0;

}


G2Packet::~G2Packet(){
	if(p_data) delete[] p_data;
	for(int i = 0; i < children.size(); i++) delete children[i];
	children.clear();
}

G2Packet::G2Packet(){
	pos = 0;
	p_data = 0;
	data_size = 0;

	type = G2_PACKET_NULL;
}

G2Packet::G2Packet(const G2Packet& g2p){
	pos = g2p.pos;
	pos = 0;
	p_data = 0;
	data_size = 0;
	if(g2p.p_data) {
		data_size = g2p.data_size;
		p_data = new byte[data_size];
		memcpy(p_data, g2p.p_data, data_size);
	}
	type = g2p.type;
	for(int i = 0; i < g2p.children.size(); i++){
		children.push_back(new G2Packet(*(g2p.children[i])));
	}
}

G2Packet& G2Packet::operator= (const G2Packet& g2p){
	if(&g2p == this) return *this;
	for(int i = 0; i < children.size(); i++) delete children[i];
	children.clear();
	if(p_data) delete[] p_data;
	pos = 0;
	p_data = 0;
	data_size = 0;
	if(g2p.p_data) {
		data_size = g2p.data_size;
		p_data = new byte[data_size];
		memcpy(p_data, g2p.p_data, data_size);
	}
	
	type = g2p.type;
	for(int i = 0; i < g2p.children.size(); i++)
		children.push_back(new G2Packet(*(g2p.children[i])));
	return *this;
}

G2Packet* G2Packet::PutChild(G2_PACKET t)
{
	G2Packet* p = new G2Packet(t);
	children.push_back(p);
	return p;
}

G2Packet* G2Packet::PutChild(const G2Packet& pk)
{
	G2Packet* p = new G2Packet(pk);
	children.push_back(p);
	return p;
}

int G2Packet::Pack(byte** p) const
{
	byte* p_children_pack = 0;
	int sz_children = 0;
	
	for(int i = 0; i < children.size(); i++){
		byte* p_pack = 0;
		int n = children[i]->Pack(&p_pack);
		p_children_pack = (byte*)realloc(p_children_pack, sz_children + n);
		assert(p_pack);
		memcpy(p_children_pack + sz_children, p_pack, n);
		sz_children += n;
		assert(p_pack);
		delete[] p_pack;
	}
	bool compound = !children.empty();
	
	int sz_payload = sz_children + data_size;
	if(compound) sz_payload += 1; //Place for zero byte
	
	byte header[12];
	int n = BuildHeader(header, compound, sz_payload);
	
	*p = new byte[n + sz_payload];
	memcpy(*p, header, n);
	
	int i = n;
	if(compound) {
		memcpy(*p + n, p_children_pack, sz_children);
		(*p)[n + sz_children] = 0;
		i += sz_children + 1;
	}
	assert(n + sz_payload - i == data_size);
	if(p_data) memcpy(*p + i, p_data, data_size);
	
	if(p_children_pack) delete[] p_children_pack;
	return n + sz_payload;
	
		
	
	
}
int G2Packet::BuildHeader(byte* p_buf, bool compound, int sz_payload) const{
	byte* p = p_buf;//header;
	
	uint32 len = sz_payload;
	G2_PACKET t = type;
	byte type_len = 
			((t & 0x000000ff) > 0) + 
			((t & 0x0000ff00) > 0) + 
			((t & 0x00ff0000) > 0) + 
			((t & 0xff000000) > 0) + 
			(((t >> 32) & 0x000000ff) > 0) + 
			(((t >> 32) & 0x0000ff00) > 0) + 
			(((t >> 32) & 0x00ff0000) > 0) + 
			(((t >> 32) & 0xff000000) > 0);
	
	byte len_len = ((len & 0x000000ff)>0) + ((len & 0x0000ff00)>0) + ((len & 0x00ff0000)>0);
	
	byte b = 0;
	b = b | (len_len << 6);
	b = b | ((type_len-1) << 3);
	if(compound) b = b | 0x04;
	//b=b | 0x02; //big endian; TODO
	*p = b;
	p++;
	if(len_len)
	{
		memcpy(p, (byte*)&len, len_len);
		p += len_len;
	}

	bool deflate = false;
	char name[type_len + 1];
	TypeToStr(t, name);
	memcpy(p, name, type_len);
	p+=type_len;
	*p = 0;
	return 1 + len_len + type_len;
}
void G2Packet::GetChildren(G2_PACKET t, std::vector<G2Packet>* p_vec) const{
	p_vec->clear();
	for(int i = 0; i < children.size(); i++)
		if(children[i]->type == t)
			p_vec->push_back(*children[i]);
	
}

void G2Packet::Show(std::string space) const{
	char name[9];
	TypeToStr(type, name);
	std::cout <<space<< name << "=>";
	for(int i = 0; i < data_size; i++){
		char c = (char)p_data[i];
		if(isalnum(c)) std::cout << c;
		else 
			printf("(%02X)", (uint8_t)c);
	} 
	
	std::cout << " |" <<data_size<< std::endl;
	for(int i = 0; i < children.size(); i++)
		children[i]->Show(space + "   ");
	
}


G2Packet::G2Packet(Packet* p)
{
	pos = 0;
	p_data = 0;
	data_size = 0;
	p->Pack(*this);
}



void TypeToStr (uint64 t, char* s)
{
	int i;
	char c;
	
	for(i = 0; ( c = ((char*)(&t))[i] ) && (i < 8); i++) //ugly, i know
		s[i] = c;
	
	s[i] = 0;
}

uint64 StrToType(const char* s){
	uint64 x = 0;
	
	for(int i = 0; *s && i < 8; i++, s++) 
		((char*)(&x))[i] = unsigned(*s);
	
	return x;
}
std::string PacketName(G2_PACKET t)
{
	char s[9];
	TypeToStr(t, s);
	return std::string(s);
}


