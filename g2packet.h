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

/**************************************************************
Idea of MAKE_NAME and packet-name encoding are from shareaza.
http://shareaza.sourceforge.com

sav.
**************************************************************/

typedef uint64 G2_PACKET;

const G2_PACKET G2_PACKET_NULL	=		MAKE_NAME(0, 0, 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_LNI	=		MAKE_NAME('L', 'N', 'I', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_KHL	=		MAKE_NAME('K', 'H', 'L', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_TS	=		MAKE_NAME('T', 'S', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_PI	=		MAKE_NAME('P', 'I', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_PO	=		MAKE_NAME('P', 'O', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_RELAY	=		MAKE_NAME('R', 'E', 'L', 'A', 'Y', 0, 0, 0);
const G2_PACKET G2_PACKET_UDP	=		MAKE_NAME('U', 'D', 'P', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_NA	=		MAKE_NAME('N', 'A', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_V	=		MAKE_NAME('V', 0, 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_NH	=		MAKE_NAME('N', 'H', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_CH	=		MAKE_NAME('C', 'H', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_GU	=		MAKE_NAME('G', 'U', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_LS	=		MAKE_NAME('L', 'S', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_HS	=		MAKE_NAME('H', 'S', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_H	=		MAKE_NAME('H', 0, 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_UPRO	=		MAKE_NAME('U', 'P', 'R', 'O', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_NICK	=		MAKE_NAME('N', 'I', 'C', 'K', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_URN	=		MAKE_NAME('U', 'R', 'N', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_URL	=		MAKE_NAME('U', 'R', 'L', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_SZR	=		MAKE_NAME('S', 'Z', 'R', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_I	=		MAKE_NAME('I', 0, 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_G	=		MAKE_NAME('G', 0, 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_DN	=		MAKE_NAME('D', 'N', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QH2	=		MAKE_NAME('Q', 'H', '2', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QHT	=		MAKE_NAME('Q', 'H', 'T', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_Q2	=		MAKE_NAME('Q', '2', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_PUSH	=		MAKE_NAME('P', 'U', 'S', 'H', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_TO	=		MAKE_NAME('T', 'O', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_SZ	=		MAKE_NAME('S', 'Z', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QKR	=		MAKE_NAME('Q', 'K', 'R', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QKA	=		MAKE_NAME('Q', 'K', 'A', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QK	=		MAKE_NAME('Q', 'K', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QA	=		MAKE_NAME('Q', 'A', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_QNA	=		MAKE_NAME('Q', 'N', 'A', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_RNA	=		MAKE_NAME('R', 'N', 'A', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_SNA	=		MAKE_NAME('S', 'N', 'A', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_RA	=		MAKE_NAME('R', 'A', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_FR	=		MAKE_NAME('F', 'R', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_D	=		MAKE_NAME('D', 0, 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_S	=		MAKE_NAME('S', 0, 0, 0, 0, 0, 0, 0);

const G2_PACKET G2_PACKET_HG	=		MAKE_NAME('H', 'G', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_MD	=		MAKE_NAME('M', 'D', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_ID	=		MAKE_NAME('I', 'D', 0, 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_CSC	=		MAKE_NAME('C', 'S', 'C', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_PART	=		MAKE_NAME('P', 'A', 'R', 'T', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_COM	=		MAKE_NAME('C', 'O', 'M', 0, 0, 0, 0, 0);
const G2_PACKET G2_PACKET_KHLR	=		MAKE_NAME('K', 'H', 'L', 'R', 0, 0, 0, 0);
const G2_PACKET G2_PACKET_KHLA	=		MAKE_NAME('K', 'H', 'L', 'A', 0, 0, 0, 0);

void TypeToStr( G2_PACKET t, char* s);
G2_PACKET StrToType(const char* s);
std::string PacketName(G2_PACKET t);

struct bad_packet{
	std::string dump;
	bad_packet():dump("no dump"){}
	bad_packet(const std::string& s):dump(s) {}
};

class G2Packet;

class Packet{
public:
	virtual void Pack(G2Packet&) = 0;
	virtual void Unpack(const G2Packet&) = 0;
};


struct G2Header{
	bool compound;
	bool big_endian;
	G2_PACKET type;
	int payload_length;
	int packet_size;
	int size;
};

const byte* ReadHeader(const byte* p, int size, G2Header& header);
int ReadPacket(const byte* p, int size, G2Packet* p_packet);



class G2Packet{
private:
	byte* p_data;
	int data_size;	
	bool exist;
	G2_PACKET type;
	std::vector<G2Packet*> children;
	mutable int pos;
	int BuildHeader(byte* p_buf, bool compound, int sz_payload) const;
public:
	G2Packet();
	G2Packet(G2_PACKET t);
	G2Packet(Packet* p);
	G2Packet(const byte* p, int size);
	G2Packet(const G2Packet& g2p);
	
	~G2Packet();
	
	G2Packet& operator= (const G2Packet& g2p);
	
	void Write(const byte* src, int len);
	void WriteString(const std::string& s);
	void WriteByte(byte b);
	void Write16(uint16 n);
	void Write32(uint32 n);
	void Write64(uint64 n);
	
	void   Read(byte* dest, int len) const;
	byte   ReadByte() const;
	uint16 Read16() const;
	uint32 Read32() const;
	uint64 Read64() const;
	const byte* Payload() const;
	
	void GetChildren(G2_PACKET t, std::vector<G2Packet>* p_vec) const;

	G2Packet* Child(G2_PACKET t) const;
	G2Packet* GetChild(G2_PACKET t) const;
	G2Packet* PutChild(const G2Packet& pk);
	G2Packet* PutChild(G2_PACKET t);
	
	void SetType(G2_PACKET t);
	int Pack(byte** p) const;
	int Size() const;
	int BytesLeft() const;
	G2_PACKET Type() const;
	void Show(std::string space = "") const;
		
};

#endif //G2PACKET_H
