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

#include "g2packet.h"
#include "misc.h"
#include "packets.h"

void Packet_QA::Pack(G2Packet& g2pk)
{
	assert(0);
}

void Packet_QA::Unpack(const G2Packet& g2pk)
{
	const G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	
	p_packet->Read(search_guid.bytes, 16);
	
	if(G2Packet* p = p_packet->Child(G2_PACKET_TS))
		timestamp = p->Read32();
	
	if(G2Packet* p = p_packet->Child(G2_PACKET_RA)){
		if(p->Size() == 2) retry_after = p->Read16();
		else retry_after = p->Read32();
	}
	
	if(G2Packet* p = p_packet->Child(G2_PACKET_FR)){
		from_address.ip = p->Read32();
		if(p->BytesLeft()) from_address.port = p->Read16();
	}
	
	std::vector <G2Packet> pk_vec;
	p_packet->GetChildren(G2_PACKET_D, &pk_vec);
	
	for(int i = 0; i < pk_vec.size(); i++) {
		address4 addr;
		uint16 leaves;
		addr.ip = pk_vec[i].Read32();
		addr.port = pk_vec[i].Read16();
		leaves = pk_vec[i].Read16();
		done_hubs[addr] = leaves;
	}
	pk_vec.clear();
	
	p_packet->GetChildren(G2_PACKET_S, &pk_vec);
	for(int i = 0; i < pk_vec.size(); i++) {
		address4 addr;
		uint32 ts;
		addr.ip = pk_vec[i].Read32();
		addr.port = pk_vec[i].Read16();
		if(pk_vec[i].BytesLeft())
			ts = pk_vec[i].Read32();
		if(timestamp && ts) ts = AdaptTime(ts, timestamp);
		else ts = time(0);
		
		try_hubs[addr] = ts;
	}
}

void Packet_QKR::Pack(G2Packet& g2pk)
{
	G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	
	p_packet->SetType(G2_PACKET_QKR);
	if(address) { 
		G2Packet* p = p_packet->PutChild(G2_PACKET_RNA);
		p->Write32(address.ip);
		p->Write16(address.port);
	}
}

void Packet_QKR::Unpack(const G2Packet& g2pk)
{
	assert(0);
}

void Packet_QKA::Pack(G2Packet& g2pk)
{
	assert(0);
}

void Packet_QKA::Unpack(const G2Packet& g2pk)
{
	const G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	G2Packet* p;
	
	p = p_packet->GetChild(G2_PACKET_QK);
	query_key = p->Read32();
	
	if(p = p_packet->Child(G2_PACKET_SNA)) {
		sender_address.ip = p->Read32();
		if(p->BytesLeft())
			sender_address.port = p->Read16();
	}
	
	if(p = p_packet->Child(G2_PACKET_QNA)) {
		queried_address.ip = p->Read32();
		queried_address.port = p->Read16();
	}
}

void Packet_QHT_Reset::Pack(G2Packet& g2pk)
{
	G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	p_packet->SetType(G2_PACKET_QHT);
	p_packet->WriteByte(0);
	p_packet->Write32(table_size);
	p_packet->WriteByte(1);
	
}

void Packet_QHT_Reset::Unpack(const G2Packet& g2pk)
{
	assert(0);
}

Packet_QHT_Patch::Packet_QHT_Patch():command(1), bits(1), p_hash(0)
{
}

Packet_QHT_Reset::Packet_QHT_Reset():command(0), infinity(1)
{
}

void Packet_QHT_Patch::Pack(G2Packet& g2pk)
{
	G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	p_packet->SetType(G2_PACKET_QHT);
	p_packet->WriteByte(1); //command patch = 1
	p_packet->WriteByte(fragment); 
	p_packet->WriteByte(total); 
	p_packet->WriteByte(deflate); 
	p_packet->WriteByte(1); //bits = 1
	p_packet->Write(p_hash, hash_len);	
}

void Packet_QHT_Patch::Unpack(const G2Packet& g2pk)
{
	assert(0);
}

void Packet_PUSH::Pack(G2Packet& g2pk)
{
	G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	p_packet->SetType(G2_PACKET_PUSH);
	p_packet->Write32(address.ip);
	p_packet->Write16(address.port);
	G2Packet* p = p_packet->PutChild(G2_PACKET_TO);
	p->Write(guid.bytes, 16);
	//address.ip = p_packet->Read32();
	//address.port = p_packet->Read16();
	
	//G2Packet* p = p_packet->Child(G2_PACKET_TO);
	//p->Read(guid.bytes, 16);
}

void Packet_PUSH::Unpack(const G2Packet& g2pk)
{
	const G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	address.ip = p_packet->Read32();
	address.port = p_packet->Read16();
	
	G2Packet* p = p_packet->GetChild(G2_PACKET_TO);
	p->Read(guid.bytes, 16);
}

void Packet_PI::Unpack(const G2Packet& g2pk)
{
	const G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	udp = false;
	relay = p_packet->Child(G2_PACKET_RELAY);
	
//	if(G2Packet* p = p_packet->Child(G2_PACKET_RELAY)) {
//		relay = true;
//	}
	if(G2Packet* p = p_packet->Child(G2_PACKET_UDP)) {
		udp = true;
		address.ip = p->Read32();
		address.port = p->Read16();
	}
}

void Packet_PI::Pack(G2Packet& g2pk)
{
	G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	p_packet->SetType(G2_PACKET_PI);
	if(relay) p_packet->PutChild(G2_PACKET_RELAY);
	if(udp) {
		G2Packet pk_udp(G2_PACKET_UDP);
		pk_udp.Write32(address.ip);
		pk_udp.Write16(address.port);
		
		p_packet->PutChild(pk_udp);
	}
}


void Packet_PO::Pack(G2Packet& g2pk)
{
	G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	p_packet->SetType(G2_PACKET_PO);
	if(relay) p_packet->PutChild(G2_PACKET_RELAY);
	
}
void Packet_PO::Unpack(const G2Packet& g2pk)
{
	const G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	relay = p_packet->Child(G2_PACKET_RELAY);
}

void Packet_LNI::Unpack(const G2Packet& g2pk)
{
	const G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	G2Packet* p;
	p = p_packet->GetChild(G2_PACKET_NA);
	address.ip = p->Read32();
	address.port = p->Read16();
	p = p_packet->GetChild(G2_PACKET_GU);
	p->Read(guid.bytes, 16);
	
	if( p = p_packet->Child(G2_PACKET_V) ) 
		vendor = p->Read32();
	
	if( p = p_packet->Child(G2_PACKET_LS) ) {
		lib_status.files = p->Read32();
		lib_status.size = p->Read32();
		lib_status.SetValid();
	}
	
	if( p = p_packet->Child(G2_PACKET_HS) ) {
		hub_status.leaves = p->Read16();
		hub_status.max_leaves = p->Read16();
		hub_status.SetValid();
	}
}

void Packet_LNI::Pack(G2Packet& g2pk)
{
	G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	p_packet->SetType(G2_PACKET_LNI);
	
	G2Packet* p;
	
	p = p_packet->PutChild(G2_PACKET_NA);
	p->Write32(address.ip);
	p->Write16(address.port);
	
	p = p_packet->PutChild(G2_PACKET_GU);
	p->Write(guid.bytes, 16);
	
	if( vendor ) {
		p = p_packet->PutChild(G2_PACKET_V);
		p->Write32(vendor);
	}
	
	if( lib_status ) {
		p = p_packet->PutChild(G2_PACKET_LS);
		p->Write32(lib_status.files);
		p->Write32(lib_status.size);
	}
	
	if( hub_status ) {
		p = p_packet->PutChild(G2_PACKET_HS);
		p->Write16(hub_status.leaves);
		p->Write16(hub_status.max_leaves);
	}
	
	
}

void Packet_KHL::Unpack(const G2Packet& g2pk)
{
	const G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	G2Packet* p;
	
	if(p = p_packet->Child(G2_PACKET_TS)) {
		timestamp = p->Read32();
	}
	else timestamp = 0;
	std::vector <G2Packet> cached_hubs;
	p_packet->GetChildren(G2_PACKET_CH, &cached_hubs);
	std::vector<G2Packet>::iterator i;
	for(i = cached_hubs.begin(); i != cached_hubs.end(); i++){
		NodeInfo ch;
		ch.address.ip = i->Read32();
		ch.address.port = i->Read16();
		ch.timestamp = i->Read32();
		
		if(timestamp > time(0)) ch.timestamp -= (timestamp - time(0));
		else ch.timestamp += time(0) - timestamp;
		
		if(p = i->Child(G2_PACKET_V)) ch.vendor = p->Read32();
		
		if(p = i->Child(G2_PACKET_GU)) p->Read(ch.guid.bytes, 16);
		
		if( p = i->Child(G2_PACKET_LS) ) {
			ch.lib_status.files = p->Read32();
			ch.lib_status.size = p->Read32();
			ch.lib_status.SetValid();
		}
	
		if( p = i->Child(G2_PACKET_HS) ) {
//			if(p->Size() == 2) {
//				ch.hub_status.leaves = p->ReadByte();
//				ch.hub_status.max_leaves = p->ReadByte();
//			}
//			else {
			ch.hub_status.leaves = p->Read16();
			if(p->Size() > 2) 
				ch.hub_status.max_leaves = p->Read16();
			else
				ch.hub_status.max_leaves = 0;
			
			ch.hub_status.SetValid();
		}
		hubs.push_back(ch);
	}
	
	std::vector <G2Packet> neighbouring_hubs;
	p_packet->GetChildren(G2_PACKET_NH, &neighbouring_hubs);
	for(i = neighbouring_hubs.begin(); i != neighbouring_hubs.end(); i++){
		NodeInfo nh;
		nh.address.ip = i->Read32();
		nh.address.port = i->Read16();
		if(p = i->Child(G2_PACKET_V)) nh.vendor = p->Read32();
		
		if(p = i->Child(G2_PACKET_GU)) p->Read(nh.guid.bytes, 16);
		
		if( p = i->Child(G2_PACKET_LS) ) {
			nh.lib_status.files = p->Read32();
			nh.lib_status.size = p->Read32();
			nh.lib_status.SetValid();
		}
	
		if( p = i->Child(G2_PACKET_HS) ) {
			if(p->Size() == 2) {
				nh.hub_status.leaves = p->ReadByte();
				nh.hub_status.max_leaves = p->ReadByte();
			}
			else {
				nh.hub_status.leaves = p->Read16();
				nh.hub_status.max_leaves = p->Read16();
			}
			nh.hub_status.SetValid();
		}
		neighbours.push_back(nh);
	}
}

void Packet_KHL::Pack(G2Packet& g2pk)
{
	G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	p_packet->SetType(G2_PACKET_KHL);
	G2Packet* p_ts = p_packet->PutChild(G2_PACKET_TS);
	p_ts->Write32(timestamp);
	
	std::vector<NodeInfo>::const_iterator i;
	for(i = hubs.begin(); i != hubs.end(); i++){
		G2Packet* p_ch = p_packet->PutChild(G2_PACKET_CH);
		p_ch->Write32(i->address.ip);
		p_ch->Write16(i->address.port);
		p_ch->Write32(i->timestamp);
		
		if(i->vendor) {
			G2Packet* p = p_ch->PutChild(G2_PACKET_V);
			p->Write32(i->vendor);
		}

		if(i->guid) {
			G2Packet* p = p_ch->PutChild(G2_PACKET_GU);
			p->Write(i->guid.bytes, 16);
		}

		if(i->lib_status) {
			G2Packet* p = p_ch->PutChild(G2_PACKET_LS);
			p->Write32(i->lib_status.files);
			p->Write32(i->lib_status.size);
		}
		
		if(i->hub_status) {
			G2Packet* p = p_ch->PutChild(G2_PACKET_HS);
			p->Write16(i->hub_status.leaves);
			if(i->hub_status.max_leaves) 
				p->Write16(i->hub_status.max_leaves);
		}
	}
	
	for(i = neighbours.begin(); i != neighbours.end(); i++){
		G2Packet* p_nh = p_packet->PutChild(G2_PACKET_NH);
		p_nh->Write32(i->address.ip);
		p_nh->Write16(i->address.port);
		
		if(i->vendor) {
			G2Packet* p = p_nh->PutChild(G2_PACKET_V);
			p->Write32(i->vendor);
		}

		if(i->guid) {
			G2Packet* p = p_nh->PutChild(G2_PACKET_GU);
			p->Write(i->guid.bytes, 16);
		}

		if(i->lib_status) {
			G2Packet* p = p_nh->PutChild(G2_PACKET_LS);
			p->Write32(i->lib_status.files);
			p->Write32(i->lib_status.size);
		}
		
		if(i->hub_status) {
			G2Packet* p = p_nh->PutChild(G2_PACKET_HS);
			p->Write16(i->hub_status.leaves);
			p->Write16(i->hub_status.max_leaves);
		}
	}
}


void Packet_QHT_Patch::Set(const byte* src, int len)
{
	if(p_hash) delete[] p_hash;
	p_hash = new byte[len];
	hash_len = len;
	memcpy(p_hash, src, len);
}

Packet_QHT_Patch::~Packet_QHT_Patch()
{
	if(p_hash) delete[] p_hash;
}

Packet_Q2::Packet_Q2(const Packet_Q2& q2)
{
	
	qkey = q2.qkey;
	guid = q2.guid;
	udp = q2.udp;
	min = q2.min;
	max = q2.max;
	compound = q2.compound;
	interest = q2.interest;
	dn = q2.dn;
	
	urns = q2.urns;
	//for(int i = 0; i < q2.urns.size(); i++)
	//{
	//	urns.push_back(new Hash(*(q2.urns[i])));
	//}
}
Packet_Q2& Packet_Q2::operator= (const Packet_Q2& q2)
{
	if(&q2 == this) return *this;
	qkey = q2.qkey;
	guid = q2.guid;
	udp = q2.udp;
	min = q2.min;
	max = q2.max;
	compound = q2.compound;
	interest = q2.interest;
	dn = q2.dn;
	urns = q2.urns;
	//for(int i = 0; i < q2.urns.size(); i++)
	//{
	//	urns.push_back(new Hash(*(q2.urns[i])));
	//}
	return *this;
}

Packet_Q2::~Packet_Q2()
{
	//for(int i = 0; i < urns.size(); i++)
		//delete urns[i];
}



void Packet_Q2::Unpack(const G2Packet& g2pk)
{
	const G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	p_packet->Read(guid.bytes, 16);
	
	if(G2Packet* p = p_packet->Child(G2_PACKET_UDP)) {
		udp.ip = p->Read32();
		udp.port = p->Read16();
		if( p->BytesLeft() ) qkey = p->Read32();
	}
	std::vector<G2Packet> vec_urns;
	p_packet->GetChildren(G2_PACKET_URN, &vec_urns);
	std::vector<G2Packet>::iterator i;
	
	std::map <std::string, int> hash_size_table;
	hash_size_table["md5"] = HashMD5::Size();
	hash_size_table["sha1"] = HashSHA1::Size();
	hash_size_table["ttr"] = HashTTR::Size();
	hash_size_table["ed2k"] = HashED2K::Size();
	hash_size_table["tree:tiger/"] = HashTTR::Size();
	hash_size_table["bp"] = HashBP::Size();
	
	for(i = vec_urns.begin(); i != vec_urns.end(); i++) {
		const byte* p_str = i->Payload();
		
		int pos = 0;
		while(pos < i->Size() && p_str[pos] != 0) {
			pos++;
		}
		
		if(pos == i->Size()) {
			throw bad_packet();
		}
		
		
		std::string prefix((const char*)p_str, pos);
		p_str += pos + 1;
		int hash_len = i->Size() - pos - 1;
		if(hash_size_table.find(prefix) == hash_size_table.end()) continue;//throw bad_packet();
		if(hash_len != hash_size_table[prefix]) throw bad_packet();
		
		if(prefix == "md5") urns.md5 = HashMD5(p_str);
		if(prefix == "sha1") urns.sha1 = HashSHA1(p_str);
		if(prefix == "ttr" || prefix == "tree:tiger/") urns.ttr = HashTTR(p_str);
		if(prefix == "ed2k") urns.ed2k = HashED2K(p_str);
		if(prefix == "bp") urns.bp = HashBP(p_str);

		//TODO ed2k
	}
	
	if(G2Packet* p = p_packet->Child(G2_PACKET_DN)){
		std::string str_dn((const char*)p->Payload(), p->Size());
		dn = Trim(str_dn);
	}
	
	if(G2Packet* p = p_packet->Child(G2_PACKET_SZR)) {
		if(p->Size() == 16) {
			min = p->Read64();
			max = p->Read64();
		}
		else {
			min = p->Read32();
			max = p->Read32();
		}
	}

	if(G2Packet* p = p_packet->Child(G2_PACKET_I)) {
		std::string str_i((const char*)p->Payload(), p->Size());
		std::vector<std::string> items;
		SplitStr(str_i, items, 0);
		for(int i = 0; i < items.size(); i++){
			if(items[i] == "URL") interest |= Interest::URL;
			else if(items[i] == "DN")  interest |= Interest::DN;
			else if(items[i] == "MD")  interest |= Interest::MD;
			else if(items[i] == "COM") interest |= Interest::COM;
			else if(items[i] == "PFS") interest |= Interest::PFS;
		}
		
	}
}

void Packet_Q2::Pack(G2Packet& g2pk)
{
	G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	p_packet->SetType(G2_PACKET_Q2);
	p_packet->Write(guid.bytes, 16);
	
	if(udp || qkey) {
		G2Packet* p = p_packet->PutChild(G2_PACKET_UDP);
		if(udp) {
			p->Write32(udp.ip);
			p->Write16(udp.port);
		}
		if(qkey) p->Write32(qkey);
	}
	
	if(!dn.empty()) {
		G2Packet* p = p_packet->PutChild(G2_PACKET_DN);
		p->Write((const byte*)dn.c_str(), dn.size());
	}
	
	if(min || max) {
		G2Packet* p = p_packet->PutChild(G2_PACKET_SZR);
		p->Write64(min);
		p->Write64(max);
	}
	
	//if(!urns.sha1.IsEmpty() && !urns.ttr.IsEmpty() && urns.bp.IsEmpty())
		//urns.bp.Set(urns.sha1, urns.ttr);
	
	if(urns.bp.IsEmpty()) {
		if(!urns.sha1.IsEmpty()) {
			G2Packet* p = p_packet->PutChild(G2_PACKET_URN);
			p->WriteString("sha1");
			p->WriteByte(0);
			p->Write(urns.sha1.Get(), urns.sha1.Size());
		}
		
		if(!urns.ttr.IsEmpty()) {
			G2Packet* p = p_packet->PutChild(G2_PACKET_URN);
			p->WriteString("ttr");
			p->WriteByte(0);
			p->Write(urns.ttr.Get(), urns.ttr.Size());
		}
	}
	else {
		G2Packet* p = p_packet->PutChild(G2_PACKET_URN);
		p->WriteString("bp");
		p->WriteByte(0);
		p->Write(urns.bp.Get(), urns.bp.Size());
	}
		
	if(!urns.md5.IsEmpty()) {
		G2Packet* p = p_packet->PutChild(G2_PACKET_URN);
		p->WriteString("md5");
		p->WriteByte(0);
		p->Write(urns.md5.Get(), urns.md5.Size());
	}

	if(!urns.ed2k.IsEmpty()) {
		G2Packet* p = p_packet->PutChild(G2_PACKET_URN);
		p->WriteString("ed2k");
		p->WriteByte(0);
		p->Write(urns.ed2k.Get(), HashED2K::Size());
	}
}



void Packet_QH2::Unpack(const G2Packet& g2pk)
{
	const G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	byte hops = p_packet->ReadByte();
	p_packet->Read(search_guid.bytes, 16);
	
	G2Packet* p;
	
	p = p_packet->GetChild(G2_PACKET_GU);
	p->Read(sender_guid.bytes, 16);
	
	if(p = p_packet->Child(G2_PACKET_NA)) {
		address.ip = p->Read32();
		address.port = p->Read16();
	}

	std::vector<G2Packet> vec_packets;
	p_packet->GetChildren(G2_PACKET_NH, &vec_packets);
	for(int i = 0; i < vec_packets.size(); i++) {
		address4 addr;
		addr.ip = vec_packets[i].Read32();
		addr.port = vec_packets[i].Read16();
		nh.push_back(addr);
	}
	vec_packets.clear();
	
	if(p = p_packet->Child(G2_PACKET_V))
		vendor = p->Read32();
	
	if(p = p_packet->Child(G2_PACKET_HG))
		group = p->ReadByte();
	
	if(G2Packet* p_upro = p_packet->Child(G2_PACKET_UPRO)) {
		if(p = p_packet->Child(G2_PACKET_NICK)) {
			byte* buf = new byte[p->Size()];
			p->Read(buf, p->Size());
			nick = std::string((const char*)buf, p->Size());
			delete[] buf;
		}
	}
	
	std::vector<G2Packet> vec_hits;
	p_packet->GetChildren(G2_PACKET_H, &vec_hits);
	for(std::vector<G2Packet>::iterator ih = vec_hits.begin(); ih != vec_hits.end(); ih++) {
		QueryHit h;
		std::vector<G2Packet> vec_urns;
		ih->GetChildren(G2_PACKET_URN, &vec_urns);
		for(std::vector<G2Packet>::iterator iurn = vec_urns.begin(); iurn != vec_urns.end(); iurn++) {
			int sz = iurn->Size();
			if(sz < 20) throw bad_packet();
			byte* p_urn = new byte[sz];
			iurn->Read(p_urn, sz);
			int hash_pos;
			for(hash_pos = 0; (hash_pos < sz) && p_urn[hash_pos]; hash_pos++);
			if(hash_pos == sz) throw bad_packet();
			hash_pos++;
			
			int hash_len = sz - hash_pos ;
			assert(hash_len > 0);
			byte* p_hash = new byte[hash_len];
			memcpy(p_hash, p_urn + hash_pos, hash_len);
			
			if( (memcmp(p_urn, "bitprint", 8) == 0 || memcmp(p_urn, "bp", 2) == 0 ) && hash_len == HashBP::Size()) {
				h.sha1.Set(p_hash);
				h.ttr.Set(p_hash + 20);
				h.bp.Set(h.sha1, h.ttr);
			}
			else if( memcmp(p_urn, "sha1", 4) == 0 && hash_len == HashSHA1::Size())
				h.sha1.Set(p_hash);
			else if( memcmp(p_urn, "md5", 3) == 0 && hash_len == HashMD5::Size())
				h.md5.Set(p_hash);
			else if( memcmp(p_urn, "ed2k", 4) == 0 && hash_len == HashED2K::Size())
				h.ed2k.Set(p_hash);
			else if( (memcmp(p_urn, "ttr", 3) == 0 || memcmp(p_urn, "tree:tiger/", 11) == 0 ) && hash_len == HashTTR::Size())
				h.ttr.Set(p_hash);
			else {
				//std::cout << "HASH PARSE FAILED IN QH PACKET" << std::endl;
				//PrintDebug(std::string((char*)p_urn, iurn->Size()));
				//std::cout << std::endl;
			}
			
			delete[] p_urn;
			delete[] p_hash;
		}
			
		if(G2Packet* pk_url = ih->Child(G2_PACKET_URL)) {
			h.available = pk_url->Size() == 0;
			
			if(!h.available) {
				byte* str = new byte[pk_url->Size()];
				pk_url->Read(str, pk_url->Size());
				h.url = std::string((char*)str, pk_url->Size());
				delete[] str;
			}
		}
			
		
		if(G2Packet* pk_sz = ih->Child(G2_PACKET_SZ)) {
			if(pk_sz->Size() == 8)
				h.size = pk_sz->Read64();
			else if (pk_sz->Size() != 4) throw bad_packet();
		}
		
		if(G2Packet* pk_dn = ih->Child(G2_PACKET_DN)) {
			if(!h.size && pk_dn->Size() < 6) throw bad_packet();
			
			int sz = h.size ? pk_dn->Size() : pk_dn->Size() - 4;
			
			if(!h.size) h.size = pk_dn->Read32();
			
			byte* str = new byte[sz];
			pk_dn->Read(str, sz);
			h.dn = std::string((char*)str, sz);
			delete[] str;
		}
	
		if(G2Packet* pk_md = ih->Child(G2_PACKET_MD)) {
			if(!pk_md->Size()) throw bad_packet();
			
			byte* str = new byte[pk_md->Size()];
			pk_md->Read(str, pk_md->Size());
			h.meta = std::string((char*)str, pk_md->Size());
			delete[] str;
		}
	
		if(G2Packet* pk_g = ih->Child(G2_PACKET_G)) 
			h.group = pk_g->ReadByte();
		
		if(G2Packet* pk_id = ih->Child(G2_PACKET_ID)) 
			h.id = pk_id->Read32();
		
		if(G2Packet* pk_csc = ih->Child(G2_PACKET_CSC)) 
			h.cached_sources = pk_csc->Read16();
	
		if(G2Packet* pk_part = ih->Child(G2_PACKET_PART)) 
			h.partial = pk_part->Read32();
		
		if(G2Packet* pk_com = ih->Child(G2_PACKET_COM)) {
			if(!pk_com->Size()) throw bad_packet();
			
			byte* str = new byte[pk_com->Size()];
			pk_com->Read(str, pk_com->Size());
			h.comment = std::string((char*)str, pk_com->Size());
			delete[] str;
		}
		
		hits.push_back(h);
	}
	
}

void Packet_QH2::Pack(G2Packet& g2pk)
{
	G2Packet* p_packet = &g2pk; //this is temporary. G2Packet will be rewritten.
	p_packet->SetType(G2_PACKET_QH2);
	p_packet->WriteByte(hops);
	p_packet->Write(search_guid.bytes, 16);
	
	G2Packet* p_gu = p_packet->PutChild(G2_PACKET_GU);
	p_gu->Write(sender_guid.bytes, 16);
	
	if(address) {
		G2Packet* p = p_packet->PutChild(G2_PACKET_NA);
		p->Write32(address.ip);
		p->Write16(address.port);
	}
	
	for(int i = 0; i < nh.size(); i++) {
		G2Packet* p = p_packet->PutChild(G2_PACKET_NH);
		p->Write32(nh[i].ip);
		p->Write16(nh[i].port);
		
	}
	
	if( ! nick.empty() & 0) {
		G2Packet* p = p_packet->PutChild(G2_PACKET_UPRO);
		p = p->PutChild(G2_PACKET_NICK);
		p->Write((const byte*)nick.c_str(), nick.size());
	}
	
	for(int i = 0; i < hits.size(); i++) {
		G2Packet* p_hit = p_packet->PutChild(G2_PACKET_H);
		
		G2Packet* p;
		
		if(!hits[i].sha1.IsEmpty() && hits[i].bp.IsEmpty()){
			p = p_hit->PutChild(G2_PACKET_URN);
			p->WriteString("sha1");
			p->WriteByte(0);
			p->Write(hits[i].sha1.Get(), HashSHA1::Size());
		}
		
		if(!hits[i].md5.IsEmpty()){
			p = p_hit->PutChild(G2_PACKET_URN);
			p->WriteString("md5");
			p->WriteByte(0);
			p->Write(hits[i].md5.Get(), HashMD5::Size());
		}
		
		if(!hits[i].ttr.IsEmpty() && hits[i].bp.IsEmpty()){
			p = p_hit->PutChild(G2_PACKET_URN);
			p->WriteString("ttr");
			p->WriteByte(0);
			p->Write(hits[i].ttr.Get(), HashTTR::Size());
		}
		
		if(!hits[i].ed2k.IsEmpty()){
			p = p_hit->PutChild(G2_PACKET_URN);
			p->WriteString("ed2k");
			p->WriteByte(0);
			p->Write(hits[i].ed2k.Get(), HashED2K::Size());
		}
		
		if(!hits[i].bp.IsEmpty()){
			p = p_hit->PutChild(G2_PACKET_URN);
			p->WriteString("bp");
			p->WriteByte(0);
			p->Write(hits[i].bp.Get(), HashBP::Size());
		}
		
/*		for(int j = 0; j < hits[i].urns.size(); j++) {
			std::string prefix;
			Hash* p_hash = hits[i].urns[j];
			if(dynamic_cast<HashSHA1> (p_hash)) prefix = "sha1";
			else if (dynamic_cast<HashMD5> (p_hash)) prefix = "md5";
			else if (dynamic_cast<HashTTR> (p_hash)) prefix = "ttr";
			else if (dynamic_cast<HashBP> (p_hash)) prefix = "bp";
			else assert(0);
			
			G2Packet* p = p_hit->PutChild(G2_PACKET_URN);
			p->Write((const byte*)prefix.c_str(), prefix.size());
			p->WriteByte(0);
			p->Write(p->Get(), p->Size());
		}
*/		
		if( hits[i].available ) {
			G2Packet* p = p_hit->PutChild(G2_PACKET_URL);
			if(!hits[i].url.empty())
				p->Write((const byte*)hits[i].url.c_str(), hits[i].url.size());
		}
		
		//G2Packet* p;
		p = p_hit->PutChild(G2_PACKET_SZ);
		p->Write64(hits[i].size);
		
		p = p_hit->PutChild(G2_PACKET_DN);
		//p->Write32(hits[i].size);
		p->Write((const byte*)hits[i].dn.c_str(), hits[i].dn.size());
		
		if(hits[i].group) {	
			p = p_hit->PutChild(G2_PACKET_G);
			p->WriteByte(hits[i].group);
		}
	}
}
