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

#ifndef G2PACKET_H
#define G2PACKET_H
#include <string>
#include "types.h"
#include "misc.h"
#include <list>
#include "buffer.h"
/**************************************************************
Idea of MAKE_NAME and packet-name encoding are from shareaza.
http://shareaza.sourceforge.net

sav.
**************************************************************/

typedef uint64 G2_PACKET;

#define MAKE_NAME(a, b, c, d, e, f, g, h) \
	(((uint64)(a))) | (((uint64)(b)) << 8) | \
	(((uint64)(c)) << 16) | (((uint64)(d)) << 24) | \
	(((uint64)(e)) << 32) | (((uint64)(f)) << 40) | \
	(((uint64)(g)) << 48) | (((uint64)(h)) << 56)

uint64 STRING_TO_NAME(const std::string& str);
std::string NAME_TO_STRING(uint64 nm);

const G2_PACKET G2_PACKET_NULL	=		MAKE_NAME(0, 0, 0, 0, 0, 0, 0, 0);

const G2_PACKET G2_PACKET_CH	=		MAKE_NAME('C', 'H', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_COM	=		MAKE_NAME('C', 'O', 'M', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_CRAWLA=		MAKE_NAME('C', 'R', 'A', 'W', 'L', 'A', 0, 0);
const G2_PACKET G2_PACKET_CRAWLR=		MAKE_NAME('C', 'R', 'A', 'W', 'L', 'R', 0, 0);
const G2_PACKET G2_PACKET_CSC	=		MAKE_NAME('C', 'S', 'C', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_CV	=		MAKE_NAME('C', 'V', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_D		=		MAKE_NAME('D', 0, 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_DN	=		MAKE_NAME('D', 'N', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_FR	=		MAKE_NAME('F', 'R', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_G		=		MAKE_NAME('G', 0, 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_GU	=		MAKE_NAME('G', 'U', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_H		=		MAKE_NAME('H', 0, 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_HG	=		MAKE_NAME('H', 'G', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_HS	=		MAKE_NAME('H', 'S', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_HAW	=		MAKE_NAME('H', 'A', 'W', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_HUB	=		MAKE_NAME('H', 'U', 'B', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_I		=		MAKE_NAME('I', 0, 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_ID	=		MAKE_NAME('I', 'D', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_KHL	=		MAKE_NAME('K', 'H', 'L', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_KHLA	=		MAKE_NAME('K', 'H', 'L', 'A', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_KHLR	=		MAKE_NAME('K', 'H', 'L', 'R', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_LEAF	=		MAKE_NAME('L', 'E', 'A', 'F', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_LNI	=		MAKE_NAME('L', 'N', 'I', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_LS	=		MAKE_NAME('L', 'S', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_MD	=		MAKE_NAME('M', 'D', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_NA	=		MAKE_NAME('N', 'A', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_NAME	=		MAKE_NAME('N', 'A', 'M', 'E', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_NH	=		MAKE_NAME('N', 'H', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_NICK	=		MAKE_NAME('N', 'I', 'C', 'K', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_PART	=		MAKE_NAME('P', 'A', 'R', 'T', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_PI	=		MAKE_NAME('P', 'I', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_PO	=		MAKE_NAME('P', 'O', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_PUSH	=		MAKE_NAME('P', 'U', 'S', 'H', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_Q2	=		MAKE_NAME('Q', '2', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QA	=		MAKE_NAME('Q', 'A', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QH2	=		MAKE_NAME('Q', 'H', '2', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QHT	=		MAKE_NAME('Q', 'H', 'T', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QK	=		MAKE_NAME('Q', 'K', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QKA	=		MAKE_NAME('Q', 'K', 'A', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QKR	=		MAKE_NAME('Q', 'K', 'R', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QNA	=		MAKE_NAME('Q', 'N', 'A', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_RA	=		MAKE_NAME('R', 'A', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_RELAY	=		MAKE_NAME('R', 'E', 'L', 'A', 'Y', 0, 0, 0);
const G2_PACKET G2_PACKET_REXT	=		MAKE_NAME('R', 'E', 'X', 'T', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_RGPS	=		MAKE_NAME('R', 'G', 'P', 'S', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_RLEAF	=		MAKE_NAME('R', 'L', 'E', 'A', 'F', 0, 0, 0);
const G2_PACKET G2_PACKET_RNA	=		MAKE_NAME('R', 'N', 'A', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_RNAME	=		MAKE_NAME('R', 'N', 'A', 'M', 'E', 0, 0, 0);
const G2_PACKET G2_PACKET_S		=		MAKE_NAME('S', 0, 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_SELF	=		MAKE_NAME('S', 'E', 'L', 'F', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_SNA	=		MAKE_NAME('S', 'N', 'A', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_SZ	=		MAKE_NAME('S', 'Z', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_SZR	=		MAKE_NAME('S', 'Z', 'R', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_TO	=		MAKE_NAME('T', 'O', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_TS	=		MAKE_NAME('T', 'S', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_UDP	=		MAKE_NAME('U', 'D', 'P', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_UPRO	=		MAKE_NAME('U', 'P', 'R', 'O', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_URL	=		MAKE_NAME('U', 'R', 'L', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_URN	=		MAKE_NAME('U', 'R', 'N', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_V		=		MAKE_NAME('V', 0, 0, 0, 0, 0, 0, 0);


struct bad_packet{
	std::string dump;
	bad_packet():dump("no dump"){}
	bad_packet(const std::string& s):dump(s) {}
};

struct packet_range {};

struct packet_incomplete {};

class G2Packet {
	typedef std::list<G2Packet*> G2Packets;
	
	byte* p_payload;
	uint length;
	uint reserved;
	G2_PACKET type;
	G2Packets children;
	
	mutable int header_size; //only for packing
	mutable int data_size; //only for packing
	
	void PackHeader(byte* header_cache, int& packet_count) const;
	int Pack(byte* p_pack, byte* header_cache, int& packet_count) const;
	int CountPackets() const;
	void CopyFrom(const G2Packet& pk);
	
public:
	
	class const_packet_iterator {
		friend class G2Packet;
		friend bool operator==(const const_packet_iterator& it1, const const_packet_iterator& it2);
		G2Packets::const_iterator it_child;
	public:
		const G2Packet* operator->();
		const G2Packet& operator*();
		const const_packet_iterator& operator++();
		const const_packet_iterator operator++(int);
	};
	
	class packet_iterator {
		friend class G2Packet;
		friend bool operator==(const packet_iterator& it1, const packet_iterator& it2);
		G2Packets::iterator it_child;
	
	public:
		G2Packet* operator->();
		G2Packet& operator*();
		const packet_iterator& operator++();
		const packet_iterator operator++(int);
		packet_iterator();
		packet_iterator(const packet_iterator& it);
		packet_iterator& operator=(const packet_iterator& it);
		packet_iterator(const G2Packets::iterator& i);
			
	};
	
	class payload_read_iterator {
		friend class G2Packet;
		const G2Packet* p_packet;
		int offset;
		
	public:
		payload_read_iterator() {};
		payload_read_iterator(const G2Packet* p): p_packet(p), offset(0) {}
		//payload_read_iterator& operator=(const payload_read_iterator& pld);
		void Read(byte* buf, uint len);
		byte ReadByte();
		uint16 Read16();
		uint32 Read32();
		uint64 Read64();
		std::string ReadString(std::string::size_type len = std::string::npos);
		int BytesLeft();
	};
	
	class payload_write_iterator {
		friend class G2Packet;
		G2Packet* p_packet;
		
	public:
		payload_write_iterator() {}
		payload_write_iterator (G2Packet* p): p_packet(p) {}
//		int offset;
		void Write(const byte* buf, int len);
		void WriteByte(byte b);
		void Write16(uint16);
		void Write32(uint32);
		void Write64(uint64);
		void WriteString(const std::string& str);
	};
	
	class payload_iterator: public payload_read_iterator, public payload_write_iterator {
	public:
		payload_iterator() {}
		payload_iterator(G2Packet* p): payload_read_iterator(p), payload_write_iterator(p) {}
	};
	
	typedef payload_read_iterator const_payload;
	typedef payload_iterator payload;
	typedef const_packet_iterator const_iterator;
	typedef packet_iterator iterator;
	
	packet_iterator packets_begin();
	packet_iterator packets_end();
	const_iterator packets_begin() const;
	const_iterator packets_end() const;
	payload_iterator payload_begin();
	const_payload payload_begin() const;
	
	static void BadPacket();
	
	G2Packet();
	G2Packet(const G2Packet& pk);
	G2Packet(G2_PACKET t);
	G2Packet(G2_PACKET t, const byte* buf, int len);
	G2Packet(const byte* buf, int len);
	G2Packet& operator=(const G2Packet& pk);
	G2Packet(Buffer& buf);
	~G2Packet();
	
	iterator AddPacket(G2_PACKET t);
	iterator AddPacket(const G2Packet& pk);
	iterator AddPacket(G2_PACKET t, uint64 x, int len);
	iterator AddPacket(G2_PACKET t, const std::string& str);
	iterator AddPacket(G2_PACKET t, const byte* buf, int len);
	
	int Pack(byte** p_pack) const;
	
	int Size() const;
	int DataSize() const;
	G2_PACKET Type() const;
	void Print(int deep = 0) const;
	const_iterator Find(G2_PACKET t) const;
	
	void Clear();
	
	int Set(const byte* buf, int len, bool root = true);
	int Set(Buffer& buf);
	byte& operator[](unsigned int index);
	const byte& operator[](unsigned int index) const;
	
	void Read(byte* buf, uint len, uint offset = 0) const;
	byte ReadByte(uint offset = 0) const;
	uint16 Read16(uint offset = 0) const;
	uint32 Read32(uint offset = 0) const;
	uint64 Read64(uint offset = 0) const;
	std::string ReadString(int offset = 0, std::string::size_type len = std::string::npos) const;
	
	void Write(const byte* buf, int len);
	void WriteByte(byte b);
	void Write16(uint16);
	void Write32(uint32);
	void Write64(uint64);
	void WriteString(const std::string& str);
	
	iterator Find(G2_PACKET t);
	int PayloadSize() const;
	const byte* PayloadData() const;
	
	
};

bool operator!=(const G2Packet::const_iterator& it1, const G2Packet::const_iterator& it2);
bool operator==(const G2Packet::const_iterator& it1, const G2Packet::const_iterator& it2);
bool operator!=(const G2Packet::iterator& it1, const G2Packet::iterator& it2);
bool operator==(const G2Packet::iterator& it1, const G2Packet::iterator& it2);

#endif //G2PACKET_H
