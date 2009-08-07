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
#include "statistics.h"
#include "debug.h"

extern Settings settings;
extern SearchManager search_manager;
extern ShareManager share_manager;
extern NetManager net_manager;
extern NodeInfo local_node_info;
extern StatisticsManager statisticsManager;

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

int DownloadManager::CountDownloaders()
{
	MLock lock(mx);
	return Downloader::Count();
}

std::vector<ID> DownloadManager::GetIds()
{
	std::vector<ID> ids;
	MLock lock(mx);
	for(std::map<ID, Download*>::iterator i = downloads.begin(); i != downloads.end(); ++i)
		ids.push_back(i->first);
	return ids;
}
bool DownloadManager::GetDownloadInfo(ID id, DownloadInfo& info)
{
	MLock lock(mx);
	Downloads::iterator i = downloads.find(id);
	if(i != downloads.end())
		i->second->GetInfo(info);
	return i != downloads.end();
}

uint DownloadManager::CreateDownload(DownloadRequest rq)
{
	if(!rq.bp.Empty()) 
		Hashes::DecomposeBP(rq.bp, rq.sha1, rq.ttr);

	if( rq.sha1.Empty() && rq.md5.Empty() && rq.ttr.Empty() && rq.ed2k.Empty() )
		return INVALID_ID;

	MLock lock (mx);
	for(Downloads::iterator i = downloads.begin(); i != downloads.end(); ++i)
	{
		DownloadInfo info;
		i->second->GetInfo(info);
		if(!rq.sha1.Empty() && rq.sha1 == info.sha1) return INVALID_ID;
		if(!rq.md5.Empty() && rq.md5 == info.md5) return INVALID_ID;
		if(!rq.ttr.Empty() && rq.ttr == info.ttr) return INVALID_ID;
		if(!rq.ed2k.Empty() && rq.ed2k == info.ed2k) return INVALID_ID;
	}
	/*if(!rq.sha1.Empty() && share_manager.Find<shr::sha1>(rq.sha1)) return INVALID_ID;
	if(!rq.md5.Empty() && share_manager.Find<shr::md5>(rq.md5)) return INVALID_ID;
	if(!rq.ttr.Empty() && share_manager.Find<shr::ttr>(rq.ttr)) return INVALID_ID;
	if(!rq.ed2k.Empty() && share_manager.Find<shr::ed2k>(rq.ed2k)) return INVALID_ID;
*/
	std::string partial_name;
	if(!rq.sha1.Empty()) partial_name += "sha1_" + rq.sha1.Encode();
	else if(!rq.ttr.Empty()) partial_name += "ttr_" + rq.ttr.Encode();
	else if(!rq.ed2k.Empty()) partial_name += "ed2k_" + rq.ed2k.Encode();
	else if(!rq.md5.Empty()) partial_name += "md5_" + rq.md5.Encode();
	else return INVALID_ID;

	//MLock lock(mx);
	Download* p = new Download(partial_name);
	if(!p->Create(rq)) 
	{
		delete p;
		return false;
	}

	ID id = GenID();
	downloads[id] = p;
	
	return id;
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

void DownloadManager::Start()
{
	typedef std::set<std::string> StrSet;
	
	verb.bas << "Loading downloads" << verb.flush;
	StrSet files;
	FindFiles(settings.general.incomplete_folder, files, false, 0);
	for(StrSet::iterator i = files.begin(); i != files.end(); i++) 
	{
		Download* p = new Download(GetFileName(*i));
		p->Load();
		downloads[GenID()] = p;
	
	}	
	verb.bas << ToString(downloads.size()) << " download(s) created." << verb.flush;
		
}

bool DownloadManager::StopDownload(ID id)
{
	MLock lock(mx);
	if(downloads.find(id) == downloads.end()) return false;
	downloads[id]->Stop();
	downloads[id]->Save();
	return true;
}

bool DownloadManager::StartDownload(ID id)
{
	MLock lock(mx);
	if(downloads.find(id) == downloads.end()) return false;
	downloads[id]->Resume();
	return true;
}

void DownloadManager::Shutdown()
{
	MLock lock(mx);
	for(std::map<uint, Download*>::iterator i = downloads.begin(); i != downloads.end(); i++) {
		i->second->Save();
		i->second->Stop();
	}
	
}

void DownloadManager::Tic()
{
	MLock lock(mx);
	for(std::map<uint, Download*>::iterator i = downloads.begin(); i != downloads.end();) {
		i->second->Tic();
		switch(i->second->Status()) 
		{
			case Download::DONE: 
			{
				DownloadInfo inf;
				i->second->GetInfo(inf);
				statisticsManager.AddDownloaded(inf.file_name, FileSize(settings.general.complete_folder + "/" + inf.file_name));
			}
			case Download::ERROR: 
			case Download::CANCELED:
			{
				std::map<uint, Download*>::iterator it_next = i;
				it_next++;
				delete i->second;
				downloads.erase(i->first);
				i = it_next;
				break;
			}
			default: ++i;
		}
	}
}

void DownloadManager::RequestPush(const GUID& guid, const address4& addr)
{
	if(net_manager.IsDirect())
	{
		const address4 self = net_manager.SelfAddress();

		G2Packet push(G2_PACKET_PUSH);
		push.Write32(self.ip);
		push.Write16(self.port);
		G2Packet::iterator child = push.AddPacket(G2_PACKET_TO);
		child->Write(guid.bytes, 16);
	
		net_manager.UdpSend(push, addr);
	}
}

bool DownloadManager::HandleGIV(const GUID& guid, AsyncSocket* p_askt)
{
	//returns true if GIV handled
	MLock lock(mx);
	
	std::map<uint, Download*>::iterator i = downloads.begin();
	while(i != downloads.end() && !i->second->HandleGIV(guid, p_askt)) ++i;
	
	return i != downloads.end();
}

