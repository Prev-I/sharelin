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
#include "sharemanager.h"

extern Settings settings;
extern SearchManager search_manager;
extern ShareManager share_manager;
extern NetManager net_manager;
extern NodeInfo local_node_info;

struct IDStruct
{
	IDStruct(const SharedFile& f): id(f.id), partial(f.partial) {}
	ID id;
	bool partial;
};

DownloadManager::DownloadManager()
{
}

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

uint DownloadManager::CreateDownload(DescriptiveFileInfo rq)
{
	if(!rq.bp.Empty()) 
		Hashes::DecomposeBP(rq.bp, rq.sha1, rq.ttr);
	
	if( rq.sha1.Empty() && rq.md5.Empty() && rq.ttr.Empty() && rq.ed2k.Empty() )
		return 0;
	
	//if we already has such download
	MLock lock(mx);
	
	std::cout << rq.sha1.Encode() << std::endl;
	
	//if we have this file in local share
	if(!rq.sha1.Empty() && share_manager.Find<shr::sha1>(rq.sha1)) return 0;
	if(!rq.md5.Empty() && share_manager.Find<shr::md5>(rq.md5)) return 0;
	if(!rq.ttr.Empty() && share_manager.Find<shr::ttr>(rq.ttr)) return 0;
	if(!rq.ed2k.Empty() && share_manager.Find<shr::ed2k>(rq.ed2k)) return 0;
	
	Download* p = new Download(this);
	if(!p->Create(rq)) 
	{
		delete p;
		return false;
	}
	
	downloads[p->GetID()] = p;
	
	p->Start();
	
	return p->GetID();
}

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
	for(std::map<uint, Download*>::iterator i = downloads.begin(); i != downloads.end(); i++) 
		i->second->GetDownloadersInfo(vec);
	
	return vec;
}

void DownloadManager::Start()
{
	verb.bas << "Loading downloads" << verb.flush;
	typedef std::vector<IDStruct> IDVec;
	IDVec ids;
	share_manager.Dump<IDStruct>(std::back_inserter(ids));
	for(IDVec::iterator i = ids.begin(); i != ids.end(); ++i)
	{
		if(i->partial)
		{
			SharedFile f;
			if(share_manager.Get<shr::id>(i->id, f))
			{
				Download* p = new Download(this);
				if(p->Load(f)) 
				{
					downloads[p->GetID()] = p;
					if(!p->Paused()) 
						p->Start();
				} 
				else 
				{
					verb.fix << "Can't load download for " << f.name << verb.flush;
					delete p;
				}
			}
			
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
