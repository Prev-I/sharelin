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

#include "downloadmanager.h"
#include "verbose.h"
#include "misc.h"
#include "settings.h"
#include "g2packet.h"
#include "gatekeeper.h"
#include "searchmanager.h"
#include "netmanager.h"
#include "link.h"

extern Settings settings;
extern SearchManager search_manager;
extern NetManager net_manager;
extern NodeInfo local_node_info;

/*class SourceSearch {
	struct SearchItem {
		uint id;
		GUID guid;
		uint32 time_started;
		bool active;
		
		SearchDescription description;
	};
	
	Mutex mx;
	
	DownloadManager* p_downloadmgr;
	
	std::map <uint, SearchItem> searches;
	
public:
	void Add(uint id, Hashes::SHA1 sha1, Hashes::MD5 md5, Hashes::TTR ttr, Hashes::ED2K ed2k);
	void Remove(uint id);
	void Tic();
	SourceSearch(DownloadManager* p_dm);
};

SourceSearch::SourceSearch(DownloadManager* p_dm)
{
	p_downloadmgr = p_dm;
}

void SourceSearch::Add(uint id, Hashes::SHA1 sha1, Hashes::MD5 md5, Hashes::TTR ttr, Hashes::ED2K ed2k)
{
	MLock lock(mx);
	
	assert(searches.find(id) == searches.end());
	
	SearchItem item;
	item.id = id;
	item.description.sha1 = sha1;
	item.description.md5 = md5;
	item.description.ttr = ttr;
	item.description.ed2k = ed2k;
	if(!sha1.Empty() && !ttr.Empty())
		item.description.bp.Set(sha1, ttr);
	item.time_started = 0;
	item.active = false;
	
	searches[id] = item;
	//std::cout << searches.size() << std::endl;
}

void SourceSearch::Remove(uint id)
{
	MLock lock(mx);
	
	if(searches.find(id) == searches.end())
		return;
	
	if(searches[id].active)
		search_manager.Remove(searches[id].guid);
	
	searches.erase(id);
}

void SourceSearch::Tic()
{
	const uint search_duration = 3 * 60; //3 min
	const uint search_interval = 15 * 60; //15 min
	
	MLock lock(mx);
	for(std::map<uint, SearchItem>::iterator i = searches.begin(); i != searches.end(); i++) {
		if(i->second.active) {
			//3 min search
			if(i->second.time_started + search_duration < time(0)) {
				i->second.active = false;
				std::vector <SearchResult> results;
				search_manager.GetResults(i->second.guid, results);
				verbose.Print("Stopping sources search (time limit) for id: " + itos(i->first) + " Results: " + itos(results.size()));
				p_downloadmgr->OnSearchResults(i->first, results);
				search_manager.Remove(i->second.guid);
			}
		}
		else {
			if(i->second.time_started + search_duration + search_interval < time(0)) {
				verbose.Print("Starting sources search for id: " + itos(i->first));
				i->second.guid = search_manager.Create(i->second.description, true);
				i->second.time_started = time(0);
				i->second.active = true;
			}
		}
	}
}
*/
DownloadManager::DownloadManager()
{
//	p_search = new SourceSearch(this);
}

/*void DownloadManager::OnSearchResults(uint id, const std::vector<SearchResult>& results)
{
	assert(downloads.find(id) != downloads.end());
	
	MLock lock(mx);
	
	downloads[id]->OnSearchResults(results);
}*/


/*Download* DownloadManager::FindByHashes::(const Hashes::* p_hash)
{
	if(p_hash->Empty()) return 0;
	
	assert(dynamic_cast<const Hashes::BP*>(p_hash) == 0);
	
	for(std::map<uint, Download*>::iterator i = downloads.begin(); i != downloads.end(); i++) {
		if(const Hashes::SHA1* p = dynamic_cast<const Hashes::SHA1*>(p_hash))
			if(*p == i->second->GetSHA1()) 
				return i->second;
		
		if(const Hashes::MD5* p = dynamic_cast<const Hashes::MD5*>(p_hash))
			if(*p == i->second->GetMD5()) 
				return i->second;
	
		if(const Hashes::TTR* p = dynamic_cast<const Hashes::TTR*>(p_hash))
			if(*p == i->second->GetTTR()) 
				return i->second;
	
		if(const Hashes::ED2K* p = dynamic_cast<const Hashes::ED2K*>(p_hash))
			if(*p == i->second->GetED2K()) 
				return i->second;
	}
	
	return 0;
}*/

/*uint DownloadManager::CreateDownload(const Link& link)
{
	Hashes::SHA1 sha1 = link.GetSHA1();
	Hashes::TTR ttr = link.GetTTR();
	Hashes::ED2K ed2k = link.GetED2K();
	Hashes::MD5 md5 = link.GetMD5();

	//if we already has such download
	if(FindByHashes::(&sha1) || FindByHashes::(&md5) || FindByHashes::(&ttr) ||  FindByHashes::(&ed2k))
		return 0; //if we have such download already
	
	Download* p = new Download(this);
	p->SetPreferredName(link.Name());
	p->AddName(link.Name());
	if(!p->Create(&sha1, &ttr, &ed2k, &md5, link.Size())){
		delete p;
		return false;
	}
	
	if(!p->Save()) 
		verb.fix << "Failed to save download info" << verb.flush;
	
	
	MLock lock(mx);
	
	downloads[p->GetID()] = p;
	
	//p_search->Add(p->GetID(), p->GetSHA1(), p->GetMD5(), p->GetTTR(), p->GetED2K());
	
	p->Start();
	
	return p->GetID();
	
}*/
	
int DownloadManager::CountDownloads()
{
	MLock lock(mx);
	return downloads.size();
}

void DownloadManager::RemoveRecently(const std::string& name)
{
	MLock lock(mx_recently);
	recently.erase(name);
}

int DownloadManager::CountDownloaders()
{
	MLock lock(mx);
	return Downloader::Count();
}

bool DownloadManager::GetDownloadInfoEx(uint32 id, DownloadInfoEx& inf)
{
	MLock lock(mx);
	if(downloads.find(id) == downloads.end()) return false;
	inf = downloads[id]->GetInfoEx();
	return true;
}

uint DownloadManager::CreateDownload(DownloadRequest rq)
{
	if(!rq.bp.Empty()) {
		Hashes::DecomposeBP(rq.bp, rq.sha1, rq.ttr);
	}
	
	if( rq.sha1.Empty() && rq.md5.Empty() && rq.ttr.Empty() && rq.ed2k.Empty() )  
		return 0;
	
	//if we already has such download
	MLock lock(mx);
	
	std::cout << rq.sha1.Encode() << std::endl;
	for(Downloads::iterator i = downloads.begin(); i != downloads.end(); i++) {
		if(!rq.sha1.Empty() && rq.sha1 != i->second->GetSHA1()) return 0;
		if(!rq.md5.Empty() && rq.md5 != i->second->GetMD5()) return 0;
		if(!rq.ttr.Empty() && rq.ttr != i->second->GetTTR()) return 0;
		if(!rq.ed2k.Empty() && rq.ed2k != i->second->GetED2K()) return 0;
	}
	
	Download* p = new Download(this);
	if(!p->Create(rq)) {//&sha1, &ttr, &rq.ed2k, &rq.md5, rq.size)){
		delete p;
		return false;
	}
	
	if(!p->Save()) 
		verb.fix << "Failed to save download info" << verb.flush;
	
	downloads[p->GetID()] = p;
	
	p->Start();
	
	return p->GetID();
}

/*uint DownloadManager::CreateDownload(GUID guid, uint id)
{
	std::vector<SearchResult> results;
	search_manager.GetResults(guid, results);
	//id is equal to index in vector. Should check it later.
	if(id >= results.size()) return false;
	
	SearchResult dlres = results[id];
	assert(dlres.id == id);

	Hashes::SHA1 sha1 = dlres.hit.sha1;
	Hashes::TTR ttr = dlres.hit.ttr;
	Hashes::ED2K ed2k = dlres.hit.ed2k;
	Hashes::MD5 md5 = dlres.hit.md5;
	if(!dlres.hit.bp.Empty()) {
		sha1 = dlres.hit.bp.GetSHA1();
		ttr = dlres.hit.bp.GetTTR();
	}
	
	//if we already has such download
	if(FindByHashes::(&sha1) || FindByHashes::(&md5) || FindByHashes::(&ttr) || 
		  FindByHashes::(&ed2k))
		return 0; //if we have such download already
	
	Download* p = new Download(this);
	p->SetPreferredName(dlres.hit.dn);
	//find other hashes, sources, info
	int64 sz = dlres.hit.size;
	for(std::vector<SearchResult>::iterator i = results.begin(); i != results.end(); i++) {
		if( (!sha1.Empty() && sha1 == i->hit.sha1) ||
			(!md5.Empty() && md5 == i->hit.md5) ||
			(!ed2k.Empty() && ed2k == i->hit.ed2k) ||
			(!ttr.Empty() && ttr == i->hit.ttr)) 
		{
			if(sha1.Empty()) sha1 = i->hit.sha1;
			if(ttr.Empty()) ttr = i->hit.ttr;
			if(ed2k.Empty()) ed2k = i->hit.ed2k;
			if(md5.Empty()) md5 = i->hit.md5;
			p->AddName(i->hit.dn);
			if(sz == 0) sz = i->hit.size;
			p->AddSource(i->sender_address, i->sender_guid, i->hubs);
		}
	}
	if(!p->Create(&sha1, &ttr, &ed2k, &md5, sz)){
		delete p;
		return false;
	}
	

	if(!p->Save()) 
		verb.fix << "Failed to save download info" << verb.flush;
	
	
	MLock lock(mx);
	
	downloads[p->GetID()] = p;
	
	//p_search->Add(p->GetID(), p->GetSHA1(), p->GetMD5(), p->GetTTR(), p->GetED2K());
	
	p->Start();
	
	return p->GetID();
}
*/
/*void DownloadManager::Detach(uint id)
{
	MLock lock(mx);
	p_search->Remove(id);
	downloads.erase(id);
	
}*/

bool DownloadManager::CancelDownload(uint id)
{
	MLock lock(mx);
	if(downloads.find(id) == downloads.end()) return false;
	Download* p = downloads[id];
	if(p->Cancel()) {
		delete p;
		downloads.erase(id);
		return true;
	}
	else
		return false;
}

std::vector<DownloaderInfo> DownloadManager::GetDownloadersInfo()
{
	std::vector<DownloaderInfo> vec;	
	MLock lock(mx);
	for(std::map<uint, Download*>::iterator i = downloads.begin(); i != downloads.end(); i++) {
		i->second->GetDownloadersInfo(vec);
	}
	return vec;
}

void DownloadManager::Start()
{
	verb.bas << "Loading downloads" << verb.flush;
	std::set<std::string> files;
	FindFiles(settings.general.incomplete_folder, files, false, 0);
	//MLock lock(mx);
	for(std::set<std::string>::iterator i = files.begin(); i != files.end(); i++) {
		Download* p = new Download(this);
		if(p->Load(GetFileName(*i))) {
			downloads[p->GetID()] = p;
	
			//p_search->Add(p->GetID(), p->GetSHA1(), p->GetMD5(), p->GetTTR(), p->GetED2K());
	
			if(!p->Paused()) p->Start();
		} else {
			verb.fix << "Can't create download for " << *i << verb.flush;
			delete p;
		}

	
	}
	verb.bas << ToString(downloads.size()) << " download(s) created." << verb.flush;
		
}

bool DownloadManager::StopDownload(ID id)
{
	MLock lock(mx);
	if(downloads.find(id) == downloads.end()) return false;
	downloads[id]->Pause();
	return true;
}

bool DownloadManager::StartDownload(ID id)
{
	MLock lock(mx);
	if(downloads.find(id) == downloads.end()) return false;
	downloads[id]->Start();
	return true;
}

void DownloadManager::Shutdown()
{
	MLock lock(mx);
	for(std::map<uint, Download*>::iterator i = downloads.begin(); i != downloads.end(); i++) {
		i->second->Stop();
	}
	
}

CompletedDownloads DownloadManager::GetDownloaded()
{
	MLock lock(mx_recently);
	return recently;
}

void DownloadManager::AddCompleted(const std::string& name)
{
	MLock lock(mx_recently);
	recently[name] = FileSize(settings.general.complete_folder + "/" + name);
}

void DownloadManager::Tic()
{
	//p_search->Tic();
	
	MLock lock(mx);
	for(std::map<uint, Download*>::iterator i = downloads.begin(); i != downloads.end();) {
		i->second->Tic();
		if(i->second->IsComplete()) {
			std::map<uint, Download*>::iterator it_next = i;
			it_next++;
			//p_search->Remove(i->first);
			delete i->second;
			downloads.erase(i->first);
			i = it_next;
		}
		else 
			i++;
	}
}

std::vector<DownloadInfo> DownloadManager::GetDownloadsInfo()
{
	std::vector<DownloadInfo> vec;
	MLock lock(mx);
	for(std::map<uint, Download*>::iterator i = downloads.begin(); i != downloads.end(); i++) {
		vec.push_back(i->second->GetInfo());
	}
	return vec;
}

void DownloadManager::RequestPush(const GUID& guid, const address4& addr)
{
	G2Packet push(G2_PACKET_PUSH);
	push.Write32(addr.ip);
	push.Write16(addr.port);
	G2Packet::iterator child = push.AddPacket(G2_PACKET_TO);
	child->Write(guid.bytes, 16);
	
	net_manager.UdpSend(push, addr);
}

bool DownloadManager::HandleGIV(const GUID& guid, AsyncSocket* p_askt)
{
	//returns true if GIV handled
	MLock lock(mx);
	
	std::map<uint, Download*>::iterator i = downloads.begin();
	while(i != downloads.end() && !i->second->HandleGIV(guid, p_askt)) i++;
	
	return i != downloads.end();
}

/*void DownloadManager::OnSearchResults(uint id, const std::vector<SearchResult>& results)
{
	mx.Lock();
	
	//if download finished and deleted while searching's tic
	if(downloads.find(id) == downloads.end()){
		mx.Unlock();
		return;
	}
	
	Download* p = downloads[id];
	mx.Unlock();
	for(std::vector<SearchResult>::const_iterator i = results.begin(); i != results.end(); i++) {
		//TODO assume that file_size can be NULL
		p->AddSource(i->sender_address, i->sender_guid, i->hubs);
		if(!i->hit.dn.empty())
			p->AddName(i->hit.dn);
		p->AddHashes::(i->hit.ttr);
		p->AddHashes::(i->hit.sha1);
		p->AddHashes::(i->hit.md5);
		p->AddHashes::(i->hit.ed2k);
		p->UpdateFileSize(i->hit.size);
	}
}*/

