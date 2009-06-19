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
#include <fstream>
#include "g2node.h"
#include "lib.h"
#include "netmanager.h"
#include "verbose.h"
#include "base32.h"

extern NetManager net_manager;
extern Settings settings;
extern NodeInfo local_node_info;

const time_t PERIOD_SAVE = 10 * 60; //10 mins

uint32 Hasher::Finished()
{
	return finished;
}

Hasher::Hasher(Lib* p)
{
	p_lib = p;
	delay = FAST;
	finished = time(0);
}
void Hasher::Start(int t)
{
	assert(finished);
	finished = 0;
	task = t;
	Thread::Start();
}
void Hasher::Stop()
{
	verb.fix << "Canceling hasher" << verb.flush;
	Thread::Cancel();
	Thread::Wait();
	verb.fix << "Hasher canceled" << verb.flush;
	finished = time(0);
}

bool Hasher::SyncFiles()
{
	verb.bas << "Synchronizing cache file structure" << verb.flush;
	//find all files from shared folders
	std::set<std::string> allfiles;
	for(uint i = 0; i < settings.lib.folders.size(); i++)
		FindFiles(settings.lib.folders[i], allfiles, true, 1);
	
	verb.bas << "Total shared files: " + itos(allfiles.size()) << verb.flush;
	//gather all file names from cache
	SharedCache* p_cache = p_lib->p_cache;
	std::set<std::string> cachefiles;
	
	verb.bas << "Comparing file lists" << verb.flush;
	MLock lock(p_lib->mx_cache);
	p_cache->GetFileNames(cachefiles);
	std::vector<std::string> files_to_remove;
	for(std::set<std::string>::iterator i = cachefiles.begin(); i != cachefiles.end(); i++) {
		std::set<std::string>::iterator p = allfiles.find(*i);
		if(p == allfiles.end()) 
			files_to_remove.push_back(*i);
		else 
			allfiles.erase(p);
	}
	
	verb.bas << "Files to remove: " <<  itos(files_to_remove.size()) << verb.flush;
	for(uint i = 0; i < files_to_remove.size(); i++)
		p_cache->RemoveByName(files_to_remove[i]);
	verb.bas << "Files to add: " << itos(allfiles.size()) << verb.flush;
	for(std::set<std::string>::iterator i = allfiles.begin(); i != allfiles.end(); i++) 
		p_cache->Add(*i);
	
	return !(files_to_remove.empty() && allfiles.empty());
}

bool Hasher::HashCache()
{
	SharedCache* p_cache = p_lib->p_cache;
	uint32 timestamp = time(0);
	verb.bas << "Hashing" << verb.flush;
	
	bool cache_changed = false;
	for(;;) {
		CancelPoint();
		std::string fname;
		
		p_lib->mx_cache.Lock();
		if( !p_cache->GetToHash(fname) ) {
			p_lib->mx_cache.Unlock();
			break;
		}
		p_lib->mx_cache.Unlock();
		
		SharedFile fi;
		fi.name = fname;
		verb.bas << "Hashing: " << fname << verb.flush;
		time_t tm_start = time(0);
		
		if(HashFile(fi.name.c_str(), &fi.size, &fi.sha1, &fi.md5, &fi.ttr, &fi.bp, &fi.ed2k, settings.lib.hash_rate * 1024)) {
			time_t tm_delay = time(0) - tm_start;
			if(tm_delay == 0) tm_delay = 1;
			verb.bas << "Hashing of " << fname << " finished. Rate: " << 
					HumanReadable(fi.size / tm_delay) + "ps" << verb.flush;
			fi.hashed = time(0);
			p_lib->mx_cache.Lock();
			p_cache->Add(fi);
			p_lib->mx_cache.Unlock();
			cache_changed = true;
		}
		if(timestamp + 5 * 60 < uint(time(0))) {
			p_lib->mx_cache.Lock();
			UpdateLib();
			p_lib->mx_cache.Unlock();
			cache_changed = false;
			timestamp = time(0);
		}
	}
	return cache_changed;
}

void Hasher::Run() 
{
	verb.adv << "Thread " << pthread_self() << ": Lib hasher" << verb.flush;

	verb.bas << "Hasher started" << verb.flush;
	bool changed = false;
	switch( task ) {
		case SYNC_FILES:
			changed = SyncFiles();
			break;
		case FULL_SCAN:
			SyncFiles();
			changed = HashCache();
			break;
	};
	
	if(changed) {
		MLock lock (p_lib->mx_cache);
		UpdateLib();
	}
	
	verb.bas << "Hashing finished" << verb.flush;
	verb.bas << "Hasher is shutting down" << verb.flush;
	finished = time(0);
}

void Hasher::UpdateLib()
{
	p_lib->p_cache->Save();
	p_lib->p_cache->BuildQueryHash(p_lib->hash_table);
	
	p_lib->UpdateQHT();
	//sharelin.SelfQHTChanged();
}


void Lib::Start()
{
	if(IsFileExists( "share.dat" )) {
		p_cache->Load();
		if(p_cache->Files() > 0) {
			status.files = p_cache->Files();
			status.size = p_cache->Size();
			status.SetValid();
			p_cache->BuildQueryHash(hash_table);
//			p_sharelin->SelfQHTChanged();
		}
	}
	else {
		if(settings.lib.folders.empty())
			verb.bas << "No folders in sharelin.conf. Please add some." << verb.flush;
		else 
			verb.bas << "lib.dat not found. Hashing folders." << verb.flush;
	}
	
	p_hasher->Start(Hasher::FULL_SCAN);
}

bool Lib::GetByHash(const HashSHA1& hash, SharedFile& fi) const
{
	MLock lock(mx_cache);
	return p_cache->FindByHash(hash, fi);
}

bool Lib::GetByHash(const HashMD5& hash, SharedFile& fi) const
{
	MLock lock(mx_cache);
	return p_cache->FindByHash(hash, fi);
}

bool Lib::GetByHash(const HashTTR& hash, SharedFile& fi) const
{
	MLock lock(mx_cache);
	return p_cache->FindByHash(hash, fi);
}

bool Lib::GetByHash(const HashED2K& hash, SharedFile& fi) const
{
	MLock lock(mx_cache);
	return p_cache->FindByHash(hash, fi);
}

bool Lib::GetByHash(const HashBP& hash, SharedFile& fi) const
{
	MLock lock(mx_cache);
	return p_cache->FindByHash(hash, fi);
}

bool Lib::UrnSearch(const HashSet& urns, SharedFile& fi)
{
	if(!urns.sha1.Empty()) 
		if(p_cache->FindByHash(urns.sha1, fi)) return true;
	
	if(!urns.md5.Empty()) 
		if(p_cache->FindByHash(urns.md5, fi)) return true;
	
	if(!urns.ttr.Empty()) 
		if(p_cache->FindByHash(urns.ttr, fi)) return true;
	
	if(!urns.ed2k.Empty()) 
		if(p_cache->FindByHash(urns.ed2k, fi)) return true;
	
	if(!urns.bp.Empty()) 
		if(p_cache->FindByHash(urns.bp, fi)) return true;
	
	return false;

}


QueryHit MakeHit(const SharedFile& fi, byte interest)
{
	QueryHit hit;
	hit.available = true;
	hit.size = fi.size;//Size();
	hit.group = 0;
	hit.partial = false;
	//if(interest & Interest::DN) 
		hit.dn = fi.RelativeName();
	hit.sha1 = fi.sha1;
	hit.md5 = fi.md5;
	hit.ttr = fi.ttr;
	hit.bp = fi.bp;
	hit.ed2k = fi.ed2k;
/*	std::cout << "HIT" << std::endl;
	std::cout << hit.dn << std::endl;
	std::cout << hit.size << std::endl;
	std::cout << hit.hash_sha1.GetBase32() << std::endl;
	std::cout << hit.hash_md5.GetHex() << std::endl;
	std::cout << hit.hash_ttr.GetBase32() << std::endl;
	std::cout << hit.hash_bp.GetBase32() << std::endl;
*/
	return hit;

}

void Lib::Tic()
{
	if(p_hasher->Finished() && (p_hasher->Finished() + 60*60 < uint(time(0))) ) {
		verb.bas << "Starting hasher" << verb.flush;
		p_hasher->Start( Hasher::FULL_SCAN );
	}
	
	if( Since( time_save ) > PERIOD_SAVE ) {
		MLock lock( mx_cache );
		p_cache->Save();
		time_save = time( 0 );
	}
}

/*void Lib::Find(const G2Packet& q2, std::vector<QueryHit>& hits)
{	
	MLock lock(mx_cache);
	if( !(q2.urns.sha1.Empty() && q2.urns.md5.Empty() && q2.urns.ttr.Empty() && q2.urns.bp.Empty() && q2.urns.ed2k.Empty() ) ){
//		std::cout << "." << std::flush;
		SharedFile fi;
		if(UrnSearch(q2.urns, fi)) {
			verb.bas << "URN match: " << fi.name << verb.flush;
			hits.push_back(MakeHit(fi, q2.interest));
			return;
		}
	}
	else {
		std::set<std::string> keywords; //separated strings
		ExtractKeywords(ToLower(q2.dn), keywords);
//		std::cout << "*" << std::flush;
		
		std::vector<SharedFile> results;
		p_cache->FindByKeywords(keywords, results);
		
		//if(results.size() > 100) verb.Fixme("Too many results on DN: " + q2.dn);
		
		//If too many results:
		while(results.size() > 10) {
			int x = rand()%results.size();
			results.erase(results.begin() + x);
		}
		for(int i = 0; i < results.size(); i++) {
			int64& size = results[i].size;
			if( ( (q2.min || q2.max) == false) || (size >= q2.min && size <= q2.max) )
				hits.push_back(MakeHit(results[i], q2.interest));
		}
		
		
		
		
	}

}
*/

void Lib::OnSearch(const G2Packet& q2, RequestSender* p_sender)
{
	address4 return_address;
	std::string dname;
	HashSet hash_set;
	GUID search_guid;
	q2.Read(search_guid.bytes, 16);
	uint64 size_min = 0, size_max = 0;
	bool urn_present = false;
	
	for(G2Packet::const_iterator i = q2.packets_begin(); i != q2.packets_end(); i++) {
		switch (i->Type()) {
			case G2_PACKET_UDP: return_address = address4(i->Read32(), i->Read16(4)); break;
			case G2_PACKET_DN: dname = i->ReadString(); break;
			case G2_PACKET_SZR: {
				const int len = i->PayloadSize() == 8 ? 4 : 8;
				i->Read((byte*)&size_min, len);
				i->Read((byte*)&size_max, len, len);
			}
				break;
			case G2_PACKET_URN:
				ExtractUrn(*i, hash_set.sha1, hash_set.ttr, hash_set.md5, hash_set.ed2k, hash_set.bp);
				ComposeHash(hash_set.sha1, hash_set.ttr, hash_set.bp);
				urn_present = true;
				
				
				break;
			//TODO add I packet
		}
	}
	//if(!dname.empty()) std::cout << dname << std::endl;
	std::vector<SharedFile> hits;
	
	mx_cache.Lock();
	if(urn_present) {
		SharedFile fi;
		if(UrnSearch(hash_set, fi)) {
			hits.push_back(fi);
			verb.bas << "URN match: " << fi.name;
			if(!hash_set.sha1.Empty()) verb.bas << " (" << hash_set.sha1.ToBase32() << ")";
			verb.bas << verb.flush;
			p_cache->IncreaseHits(fi.name);
		}
	} else {
		p_cache->Find(dname, hits);//std::cout << "FIXME: DN search disabled" << std::endl;
	} 
	mx_cache.Unlock();
	
	if(hits.empty()) return;
	
	G2Packet qh(G2_PACKET_QH2);
	qh.WriteByte(0);
	qh.Write(search_guid.bytes, 16);
	
	G2Packet::iterator child;
	
	child = qh.AddPacket(G2_PACKET_NA);
	child->Write32(local_node_info.address.ip);
	child->Write16(local_node_info.address.port);
	
	child = qh.AddPacket(G2_PACKET_GU);
	child->Write(local_node_info.guid.bytes, 16);
	
	std::vector <address4> hubs;
	net_manager.GetNeighbors(hubs);
	
	//TODO add V packet
	
	child = qh.AddPacket(G2_PACKET_UPRO);
	child = child->AddPacket(G2_PACKET_NICK);
	child->WriteString(settings.general.user_name);
	
	for(uint i = 0; i < hits.size(); i++) {
		G2Packet::iterator child_h = qh.AddPacket(G2_PACKET_H);
		
		SharedFile& hit = hits[i];
		
		if(hit.bp.Empty() && !hit.sha1.Empty()) {
			child = child_h->AddPacket(G2_PACKET_URN);
			child->WriteString("sha1");
			child->WriteByte(0);
			child->Write(hit.sha1.Get(), HashSHA1::Size());
		}
					
		if(hit.bp.Empty() && !hit.ttr.Empty()) {
			child = child_h->AddPacket(G2_PACKET_URN);
			child->WriteString("ttr");
			child->WriteByte(0);
			child->Write(hit.ttr.Get(), HashTTR::Size());
		}
	
		if(!hit.md5.Empty()) {
			child = child_h->AddPacket(G2_PACKET_URN);
			child->WriteString("md5");
			child->WriteByte(0);
			child->Write(hit.md5.Get(), HashMD5::Size());
		}
	
		if(!hit.ed2k.Empty()) {
			child = child_h->AddPacket(G2_PACKET_URN);
			child->WriteString("ed2k");
			child->WriteByte(0);
			child->Write(hit.ed2k.Get(), HashED2K::Size());
		}
	
		if(!hit.ttr.Empty()) {
			child = child_h->AddPacket(G2_PACKET_URN);
			child->WriteString("bp");
			child->WriteByte(0);
			child->Write(hit.bp.Get(), HashBP::Size());
		}
		
		//TODO only if we have it
		child_h->AddPacket(G2_PACKET_URL);
		
		child = child_h->AddPacket(G2_PACKET_SZ);
		child->Write64(hit.size);
		
		child = child_h->AddPacket(G2_PACKET_DN);
		child->WriteString(hit.RelativeName());
	}
	if(return_address.empty()) p_sender->Send(qh);
	else net_manager.UdpSend(qh, return_address);
}

std::string LibItem::FullName() const
{
	return path;
}

UserShare Lib::GetUserShare()
{
	MLock lock( mx_cache );
	return p_cache->GetUserShare();
}

std::string LibItem::Name() const
{
	std::string::size_type pos = path.find_last_of('/');
	if(pos == std::string::npos) return path;
	return path.substr(pos + 1);
}

QueryHit LibItem::Hit(byte interest) const{
	QueryHit hit;
	hit.available = true;
	hit.size = size;//Size();
	hit.group = 0;
	hit.partial = false;
	//if(interest & Interest::DN) 
		hit.dn = Name();
	hit.sha1 = sha1;
	hit.md5 = md5;
	hit.ttr = ttr;
	hit.bp = bp;
	hit.ed2k = ed2k;
	return hit;

}

void Lib::UpdateQHT(G2Node* p_node)
{
	G2Packet qht_reset(G2_PACKET_QHT);
	qht_reset.WriteByte(0);
	qht_reset.Write32(hash_table.SizeInBits());
	qht_reset.WriteByte(1);
	if(p_node) p_node->Send(qht_reset);
	else net_manager.Dispatch(qht_reset, HUB);
	
	//TODO this mechanism is BAD. Rewrite.
	const int packet_size = 1024;
	byte* inverted_qht = new byte[hash_table.Size()];
	mx_qht.Lock();
	for(int i = 0; i < hash_table.Size(); i++)
		inverted_qht[i] = 0xFF - *(hash_table.GetHashPtr() + i);
	mx_qht.Unlock();
	
	uint32 comp_len = hash_table.Size() + hash_table.Size()/10 + 12 + 1;
	byte* compressed = new byte[comp_len];
	assert(Compress(compressed, comp_len, inverted_qht, hash_table.Size()));
//	assert(compressed_table);
	byte total = comp_len / packet_size + 1;
	
	uint32 x = 0;
	for(byte n = 0; n < total; n++){
		G2Packet qht_patch(G2_PACKET_QHT);
		qht_patch.WriteByte(1); //command
		qht_patch.WriteByte(n + 1); //fragment no
		qht_patch.WriteByte(total); //total fragments
		qht_patch.WriteByte(1); //compressed
		qht_patch.WriteByte(1); //g2
		int left = comp_len - n * packet_size;
		int len = (left > packet_size) ? packet_size : left;
		qht_patch.Write(compressed + n * packet_size, len);
		
		if(p_node) p_node->Send(qht_patch);
		else net_manager.Dispatch(qht_patch, HUB);
		
		x += len;
	}
	delete [] compressed;
	delete [] inverted_qht;
	
}


LibStatus Lib::Status()
{ 
	return status; 
}

Lib::Lib()
{
	//p_files_tree = new Tree<std::string>();
	//p_files_tree->Add("/");
	//p_sharelin = p;
	time_save = time(0);
	p_hasher = new Hasher(this);
	p_cache = new SharedCache();
}
