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
#include "sharemanager.h"
#include "netmanager.h"
#include "verbose.h"
#include <iostream>
#include "settings.h"
#include "uicommons.h"

extern Settings settings;
extern NetManager net_manager;
extern Settings settings;
extern NodeInfo local_node_info;

const time_t PERIOD_SAVE = 30; //10 mins
const time_t PERIOD_QHT =  5 * 60; //10 mins
const time_t PERIOD_SYNC = 30 * 60; //30 mins

typedef std::set<std::string> StrSet;
typedef std::vector<std::string> StrVec;

typedef std::pair<std::string, bool> FileWithType; 
struct SF_to_FileWithType
{
	FileWithType operator()(const SharedFile& sf)
	{
		return FileWithType(sf.name, sf.partial);
	}
};

class SMThread: public Thread {
	ShareManager* p_sm;
	time_t time_sync;
	
	void Run(); //thread
	void SyncFiles();
	void HashSomething();
	StrSet GetNamesFromCache();
	
public:
	SMThread(ShareManager* p);
};


SMThread::SMThread(ShareManager* p)
{
	p_sm = p;
	time_sync = 0;
}

StrSet SMThread::GetNamesFromCache()
{
	std::vector<FileWithType> files;
	p_sm->p_cache->Dump(std::back_inserter(files), SF_to_FileWithType());

	StrSet complete_files;
	for(size_t i = 0; i < files.size(); ++i)
		if(!files[i].second)
			complete_files.insert(files[i].first);

	return complete_files;
}

void SMThread::SyncFiles()
{
	verb.bas << "Synchronizing cache file structure" << verb.flush;
	
	//find all files from shared folders
	StrSet allfiles;
	for(uint i = 0; i < settings.lib.folders.size(); i++)
		FindFiles(settings.lib.folders[i], allfiles, true, 1);
	verb.bas << "Total shared files: " + ToString(allfiles.size()) << verb.flush;
	
	//gather all file names from cache
	verb.bas << "Comparing file lists" << verb.flush;
	SharedCache* p_cache = p_sm->p_cache;
	MLock lock(p_sm->mx_cache);
	StrSet cachefiles = GetNamesFromCache(); 
	
	bool cache_changed = false;
	//removing files that aren't exist.
	for(StrSet::iterator i = cachefiles.begin(); i != cachefiles.end(); i++) 
	{
		StrSet::iterator p = allfiles.find(*i);
		if(p == allfiles.end()) 
		{
			p_cache->Remove(*i);
			cache_changed = true;
		}
		else allfiles.erase(p);
	}
	
	cache_changed = allfiles.empty() ? cache_changed : true;
	
	//add files that left in allfiles
	verb.bas << "Files to add: " << ToString(allfiles.size()) << verb.flush;
	for(StrSet::iterator i = allfiles.begin(); i != allfiles.end(); i++) 
		p_cache->Add(*i);
	
	if(cache_changed) p_sm->OnCacheChanged();
}

void SMThread::HashSomething()
{
	SharedFile sfile;
	SharedCache* p_cache = p_sm->p_cache;
	
	p_sm->mx_cache.Lock();
	if(!p_cache->GetToHash(sfile)) 
	{
		p_sm->mx_cache.Unlock();
		return;
	}
	p_sm->mx_cache.Unlock();
	
	verb.bas << "Hashing: " << sfile.name << verb.flush;
	time_t tm_start = time(0);
	
	if(HashFile(sfile.name.c_str(), &sfile.size, &sfile.sha1, &sfile.md5, &sfile.ttr, &sfile.bp, &sfile.ed2k, settings.lib.hash_rate * 1024)) 
	{
		sfile.hashed = time(0);
		time_t tm_delay = time(0) - tm_start;
		if(tm_delay == 0) tm_delay = 1;
		verb.bas << "Hashing of " << sfile.name << " finished. Rate: " << ui::HumanReadable(sfile.size / tm_delay) + "ps" << verb.flush;
		p_sm->mx_cache.Lock();
		p_cache->Add(sfile);
		p_sm->mx_cache.Unlock();
	} 
	else 
	{
		MLock lock(p_sm->mx_cache);
		p_cache->Remove(sfile.name);
	}
	
	p_sm->OnCacheChanged();
}

void SMThread::Run() 
{
	verb.adv << "Thread " << pthread_self() << ": SMThread" << verb.flush;
	verb.bas << "SMThread started" << verb.flush;
	
	for(;;) 
	{
		usleep(250 * 1000);
		
		if(Since(time_sync) >= PERIOD_SYNC) 
		{
			SyncFiles();
			time_sync = time(0);
		}
		
		HashSomething();
	}

}

void ShareManager::OnCacheChanged()
{
	cache_changed_ = true;
}

void ShareManager::Start()
{
	if(FileExists( "share.dat" )) {
		p_cache->Load();
		p_cache->Status(status.files, status.size);
		if(status.files > 0) 
			p_cache->BuildQueryHash(hash_table);
		
	}
	else {
		if(settings.lib.folders.empty())
			verb.bas << "No folders in sharelin.conf. Please add some." << verb.flush;
		else 
			verb.bas << "lib.dat not found. Hashing folders." << verb.flush;
	}
	
	p_smthread->Start();
}

void ShareManager::RegisterUpload(const std::string& name, IP ip)
{
	SharedFile f;
	MLock lock(mx_cache);
	if(p_cache->Get<shr::name>(name, f))
	{
		f.requests++;
		p_cache->Update(f);
		std::pair< std::set<FileRequest>::iterator, bool > i;
		i = unique_requests.insert(FileRequest(f.name, ip));
	}
}

bool ShareManager::UrnSearch(const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::MD5& md5, const Hashes::ED2K& ed2k, SharedFile& fi)
{
	if(!sha1.Empty() && p_cache->Get<shr::sha1>(sha1, fi)) return true;
	if(!md5.Empty() && p_cache->Get<shr::md5>(md5, fi)) return true;
	if(!ttr.Empty() && p_cache->Get<shr::ttr>(ttr, fi)) return true;
	if(!ed2k.Empty() && p_cache->Get<shr::ed2k>(ed2k, fi)) return true;
	return false;
}


void ShareManager::Tic()
{
	if(cache_changed_ && Since(time_qht_) > PERIOD_QHT) 
	{
		cache_changed_ = false;
		time_qht_ = time(0);
		mx_cache.Lock();
		p_cache->BuildQueryHash(hash_table);
		mx_cache.Unlock();
		UpdateQHT();
	}
	
	if( Since( time_save ) > PERIOD_SAVE ) 
		Save();
}

void ShareManager::OnSearch(const G2Packet& q2, RequestSender* p_sender)
{
	address4 return_address;
	std::string dname;
	GUID search_guid;
	q2.Read(search_guid.bytes, 16);
	uint64 size_min = 0, size_max = 0;
	bool urn_present = false;
	
	Hashes::SHA1 sha1;
	Hashes::TTR ttr;
	Hashes::MD5 md5;
	Hashes::ED2K ed2k;
	Hashes::BP bp;
	
	for(G2Packet::const_iterator i = q2.begin(); i != q2.end(); i++) {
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
				ExtractUrn(*i, sha1, ttr, md5, ed2k, bp);
				if(!bp.Empty())
					Hashes::DecomposeBP(bp, sha1, ttr);
				urn_present = true;
				
				
				break;
			//TODO add I packet
		}
	}
	//if(!dname.empty()) std::cout << dname << std::endl;
	std::vector<SharedFile> hits;
	
	if(urn_present) 
	{
		MLock lock(mx_cache);
		SharedFile f;
		if(UrnSearch(sha1, ttr, md5, ed2k, f)) 
		{
			hits.push_back(f);
			f.hits++;
			p_cache->Update(f);
			verb.bas << "URN match: " << f.name;
			if(!sha1.Empty()) verb.bas << " (" << sha1.Encode() << ")";
			verb.bas << verb.flush;
		}
	} 
	else 
	{
		MLock lock(mx_cache);
		p_cache->GetByDn(dname, hits);//std::cout << "FIXME: DN search disabled" << std::endl;
	} 
	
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
		
		if(hit.bp.Empty() && !hit.sha1.Empty()) 
		{
			child = child_h->AddPacket(G2_PACKET_URN);
			child->WriteString("sha1");
			child->WriteByte(0);
			child->Write(hit.sha1.Get(), Hashes::SHA1::Size());
		}
					
		if(hit.bp.Empty() && !hit.ttr.Empty()) 
		{
			child = child_h->AddPacket(G2_PACKET_URN);
			child->WriteString("ttr");
			child->WriteByte(0);
			child->Write(hit.ttr.Get(), Hashes::TTR::Size());
		}
	
		if(!hit.md5.Empty()) 
		{
			child = child_h->AddPacket(G2_PACKET_URN);
			child->WriteString("md5");
			child->WriteByte(0);
			child->Write(hit.md5.Get(), Hashes::MD5::Size());
		}
	
		if(!hit.ed2k.Empty()) 
		{
			child = child_h->AddPacket(G2_PACKET_URN);
			child->WriteString("ed2k");
			child->WriteByte(0);
			child->Write(hit.ed2k.Get(), Hashes::ED2K::Size());
		}
	
		if(!hit.ttr.Empty()) 
		{
			child = child_h->AddPacket(G2_PACKET_URN);
			child->WriteString("bp");
			child->WriteByte(0);
			child->Write(hit.bp.Get(), Hashes::BP::Size());
		}
		
		//TODO only if we have it
		child_h->AddPacket(G2_PACKET_URL);
		
		child = child_h->AddPacket(G2_PACKET_SZ);
		child->Write64(hit.size);
		
		child = child_h->AddPacket(G2_PACKET_DN);
		child->WriteString(RelativeName(hit.name));
	}
	if(return_address.Empty()) p_sender->Send(qh);
	else net_manager.UdpSend(qh, return_address);
}

void ShareManager::UpdateQHT(G2Node* p_node)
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
	byte total = comp_len / packet_size;
	if(comp_len % packet_size) total++;
	
	assert(comp_len / packet_size + 1 < 256);
	uint32 x = 0;
	for(byte n = 0; n < total; n++){
		G2Packet qht_patch(G2_PACKET_QHT);
		qht_patch.WriteByte(1); //command
		qht_patch.WriteByte(n + 1); //fragment no
		qht_patch.WriteByte(total); //total fragments
		qht_patch.WriteByte(1); //compressed
		qht_patch.WriteByte(1); //g2
		int left = comp_len - n * packet_size;
		assert(left > 0);
		int len = (left > packet_size) ? packet_size : left;
//		assert(int(n) * packet_size + len <= comp_len);
		qht_patch.Write(compressed + n * packet_size, len);
		
		if(p_node) p_node->Send(qht_patch);
		else net_manager.Dispatch(qht_patch, HUB);
		
		x += len;
	}
	delete[] compressed;
	delete[] inverted_qht;
	
}


LibStatus ShareManager::Status()
{ 
	return status; 
}

ShareManager::ShareManager()
{
	time_qht_ = time(0);
	cache_changed_ = false;
	time_save = time(0);
	p_smthread = new SMThread(this);
	p_cache = new SharedCache();
}

void ShareManager::Add(SharedFile& f) 
{
	MLock lock(mx_cache);
	p_cache->Add(f);
}

void ShareManager::Update(const SharedFile& f) 
{
	MLock lock(mx_cache);
	p_cache->Update(f);
}
	
void ShareManager::Remove(ID id) 
{
	MLock lock(mx_cache);
	p_cache->Remove(id);
}
	
void ShareManager::Save()
{
	MLock lock( mx_cache );
	p_cache->Save();
	time_save = time(0);
}
