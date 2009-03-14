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

extern NetManager net_manager;
extern Settings settings;
extern NodeInfo local_node_info;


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
	for(int i = 0; i < settings.lib.folders.size(); i++)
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
	for(int i = 0; i < files_to_remove.size(); i++)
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
		
		FileInfo fi;
		fi.fullname = fname;
		verb.bas << "Hashing: " << fname << verb.flush;
		time_t tm_start = time(0);
		
		if(HashFile(fi.fullname.c_str(), &fi.size, &fi.sha1, &fi.md5, &fi.ttr, &fi.bp, &fi.ed2k, settings.lib.hash_rate * 1024)) {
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
		if(timestamp + 5 * 60 < time(0)) {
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
	if(IsFileExists("lib.dat")) {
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


bool Lib::GetByHash(const HashSHA1& hash, FileInfo& fi) const
{
	MLock lock(mx_cache);
	return p_cache->FindByHash(hash, fi);
}

bool Lib::GetByHash(const HashMD5& hash, FileInfo& fi) const
{
	MLock lock(mx_cache);
	return p_cache->FindByHash(hash, fi);
}

bool Lib::GetByHash(const HashTTR& hash, FileInfo& fi) const
{
	MLock lock(mx_cache);
	return p_cache->FindByHash(hash, fi);
}

bool Lib::GetByHash(const HashED2K& hash, FileInfo& fi) const
{
	MLock lock(mx_cache);
	return p_cache->FindByHash(hash, fi);
}

bool Lib::GetByHash(const HashBP& hash, FileInfo& fi) const
{
	MLock lock(mx_cache);
	return p_cache->FindByHash(hash, fi);
}

bool Lib::UrnSearch(const HashSet& urns, FileInfo& fi)
{
	if(!urns.sha1.IsEmpty()) 
		if(p_cache->FindByHash(urns.sha1, fi)) return true;
	
	if(!urns.md5.IsEmpty()) 
		if(p_cache->FindByHash(urns.md5, fi)) return true;
	
	if(!urns.ttr.IsEmpty()) 
		if(p_cache->FindByHash(urns.ttr, fi)) return true;
	
	if(!urns.ed2k.IsEmpty()) 
		if(p_cache->FindByHash(urns.ed2k, fi)) return true;
	
	if(!urns.bp.IsEmpty()) 
		if(p_cache->FindByHash(urns.bp, fi)) return true;
	
	return false;

}


QueryHit MakeHit(const FileInfo& fi, byte interest)
{
	QueryHit hit;
	hit.available = true;
	hit.size = fi.size;//Size();
	hit.group = 0;
	if(interest & Interest::PFS) hit.partial = false;
	//if(interest & Interest::DN) 
		hit.dn = fi.Name();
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
	if(p_hasher->Finished() && (p_hasher->Finished() + 60*60 < time(0)) ) {
		verb.bas << "Starting hasher" << verb.flush;
		p_hasher->Start(Hasher::FULL_SCAN);
	}
}

void Lib::Find(const Packet_Q2& q2, std::vector<QueryHit>& hits)
{	
	MLock lock(mx_cache);
	if( !(q2.urns.sha1.IsEmpty() && q2.urns.md5.IsEmpty() && q2.urns.ttr.IsEmpty() && q2.urns.bp.IsEmpty() && q2.urns.ed2k.IsEmpty() ) ){
//		std::cout << "." << std::flush;
		FileInfo fi;
		if(UrnSearch(q2.urns, fi)) {
			verb.bas << "URN match: " << fi.fullname << verb.flush;
			hits.push_back(MakeHit(fi, q2.interest));
			return;
		}
	}
	else {
		std::set<std::string> keywords; //separated strings
		ExtractKeywords(ToLower(q2.dn), keywords);
//		std::cout << "*" << std::flush;
		
		std::vector<FileInfo> results;
		p_cache->FindByKeywords(keywords, results);
		
		//if(results.size() > 100) verb.Fixme("Too many results on DN: " + q2.dn);
		
		//If too many results:
		while(results.size() > 10) {
			int x = rand()%results.size();
			results.erase(results.begin() + x);
		}
/*		if(results.size() >= 10) {
			std::cout << "DN: " << q2.dn << " RES: " << results.size() <<std::endl<< std::flush;
		}
		*/
		for(int i = 0; i < results.size(); i++) {
			int64& size = results[i].size;
			if( ( (q2.min || q2.max) == false) || (size >= q2.min && size <= q2.max) )
				hits.push_back(MakeHit(results[i], q2.interest));
		}
		
		
		
		
	}

}

void Lib::OnSearch(const G2Packet& packet, RequestSender* p_sender)
{
	Packet_Q2 q2(packet);
	//TODO: compound URNs
	std::vector<QueryHit> hits;
	Find(q2, hits);
	
	if(hits.empty()){
		 return;
	}
	Packet_QH2 qh;
	qh.sender_guid = local_node_info.guid;
	qh.search_guid = q2.guid;
	qh.address = local_node_info.address;
	qh.hops = 0;
	
	net_manager.GetNeighbors(qh.nh);
	//mx_nodes.Lock();
	//for(int i = 0; i < nodes.size(); i++) qh.nh.push_back(nodes[i]->Info().address);
	//mx_nodes.Unlock();
	
	qh.vendor = local_node_info.vendor;
	qh.hits = hits;
	qh.nick = settings.general.user_name;
	G2Packet g2qh(&qh);
	
	if(q2.udp)
	{
		net_manager.UdpSend(g2qh, q2.udp);
	}
	else{
		p_sender->Send(g2qh);
	}
}

/*
Tree<std::string>::Handle Lib::AddPath(const std::string& path)
{
	std::vector<std::string> parts;
	SplitStr(path, parts, "/");
	Tree<std::string>::Handle hplace = p_files_tree->Top();
	Tree<std::string>::Handle hparent = p_files_tree->Top();
	
	for(int i = 0; i < parts.size(); i++) {
//		std::cout << "adding: " << items[i] << std::endl;
		Tree<std::string>::Handle hi = p_files_tree->GetChild(hparent);
		while(hi) {
			if(p_files_tree->Get(hi) == parts[i]) 
				break;
			hi = p_files_tree->GetNext(hi);
		}
		if( hi ) hparent = hi;
		else {
			hparent = p_files_tree->Add(parts[i], hparent);
		}
	}
	return hparent;
		
}
*/		
void Lib::UpdateQHT(G2Node* p_node)
{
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
	
	Packet_QHT_Reset qht_reset;
	qht_reset.table_size = hash_table.SizeInBits();
	G2Packet pk_reset(&qht_reset);
	
	std::vector<G2Packet> vec;
	vec.push_back(pk_reset);
	uint32 x = 0;
	for(byte n = 0; n < total; n++){
		Packet_QHT_Patch patch;
		patch.fragment = n + 1;
		patch.total = total;
		patch.deflate = 1;
		const byte* p = compressed + n * packet_size;
		int left = comp_len - n * packet_size;
		int len = (left > packet_size) ? packet_size : left;
		patch.Set(p, len);
		G2Packet pk_patch(&patch);
		//patch.Pack(pk_patch);
		vec.push_back(pk_patch);
		x+=len;
	}
	delete [] compressed;
	delete [] inverted_qht;
	
	for(int j = 0; j < vec.size(); j++) {
		if(p_node)
			p_node->Send(vec[j]);
		else 
			net_manager.Dispatch(vec[j], HUB);
	}
	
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
	p_hasher = new Hasher(this);
	p_cache = new SharedCache();
}
