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

#ifndef PACKETS_H
#define PACKETS_H
#include "hash.h"
#include "g2packet.h"
//class G2Packet;
class Packet_PUSH: public Packet {
public:
	GUID guid;
	address4 address;
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
	Packet_PUSH() {}
	Packet_PUSH(const G2Packet& g2pk) { Unpack(g2pk); }
};

class Packet_QKR: public Packet {
public:
	address4 address;
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
};

class Packet_QKA: public Packet {
public:
	uint32 query_key;
	address4 sender_address;
	address4 queried_address;
	
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
	Packet_QKA(const G2Packet& g2pk) { Unpack(g2pk); }
};

class Packet_QA: public Packet {
public:
	GUID search_guid;
	uint32 timestamp;
	std::map<address4, uint16> done_hubs;
	std::map<address4, uint32> try_hubs;
	uint32 retry_after;
	address4 from_address;
	
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
	Packet_QA(const G2Packet& g2pk):timestamp(0), retry_after(0) { Unpack(g2pk); }
};

class Packet_PI: public Packet {
public:
	Packet_PI(): relay(0), udp(0) {}
	Packet_PI(const G2Packet& g2pk) { Unpack(g2pk); }
	bool relay;
	bool udp;
	address4 address;
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
};

class Packet_PO: public Packet {
public:
	Packet_PO(const G2Packet& g2pk) { Unpack(g2pk); }
	Packet_PO() {}
	bool relay;
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
};

class Packet_LNI: public Packet, public NodeInfo{
public:
	Packet_LNI(const G2Packet& g2pk) { Unpack(g2pk); }
	Packet_LNI() { }
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
};

struct Packet_KHL: public Packet{
	uint32 timestamp; //4
	std::vector <NodeInfo> hubs;
	std::vector <NodeInfo> neighbours;
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
	Packet_KHL() {}
	Packet_KHL(const G2Packet& g2pk) { Unpack(g2pk); }
};
namespace Interest{
	const byte URL = 1 << 0;
	const byte DN  = 1 << 1;
	const byte MD  = 1 << 2;
	const byte COM = 1 << 3;
	const byte PFS = 1 << 4;
}

class Packet_Q2: public Packet {
public:
	Packet_Q2(const Packet_Q2& q2);
	Packet_Q2& operator= (const Packet_Q2& q2);
	Packet_Q2(): qkey(0), min(0), max(0), interest(0){}
	GUID guid;
	address4 udp;
	uint32 qkey;
	int64 min;
	int64 max;
	byte interest;
	//std::vector <std::string> dn;
	std::string dn;
	HashSet urns;
	//std::vector <Hash*> urns;
	//HashSHA1 hash_sha1;
	//HashMD5 hash_md5;
	//HashTTR hash_ttr;
	//HashBP hash_bp;
	bool compound;
	Packet_Q2(const G2Packet& g2pk):qkey(0), min(0), max(0), interest(0) {Unpack(g2pk); }
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
	~Packet_Q2();
	
};

struct QueryHit{
	bool available;
	//std::vector<Hash> urns;
	HashSHA1 sha1;
	HashMD5 md5;
	HashTTR ttr;
	HashED2K ed2k;
	HashBP bp;
	std::string url;
	std::string dn;
	std::string meta;
	uint32 id;
	uint16 cached_sources;
	uint32 partial;
	int64 size;
	byte group;
	std::string comment;
	QueryHit(): available(false), partial(0), id(0), size(0), group(0){}
};

struct Packet_QH2: public Packet {
	byte hops;
	byte group;
	GUID search_guid;
	GUID sender_guid;
	address4 address;
	std::vector<address4> nh;
	uint32 vendor;
	std::vector<QueryHit> hits;
	std::string nick;
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
	Packet_QH2():hops(0), group(0), vendor(0) {}
	Packet_QH2(const G2Packet& g2pk): hops(0), group(0), vendor(0) { Unpack(g2pk); }
};

class Packet_QHT_Reset: public Packet {
public:
	Packet_QHT_Reset();
	byte command; // = 0 (reset)
	uint32 table_size; // = 2^(size_in_bits)
	byte infinity; // = 1	
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
};

class Packet_QHT_Patch:public Packet{
	byte* p_hash;
	int hash_len;
public:
	byte command; // = 1 (patch)
	byte fragment; // = number of this patch fragment
	byte total; // = number of patch fragments
	byte deflate; // = 0 for none, = 1 for deflate
	byte bits; // = 1 for Gnutella2
	void Set(const byte* src, int len);
	~Packet_QHT_Patch();
	void Pack(G2Packet& g2pk);
	void Unpack(const G2Packet& g2pk);
	Packet_QHT_Patch();
	
};

#endif //PACKETS_H
