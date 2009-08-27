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

bool CompareDownloads(Download* p1, Download* p2)
{
	const Download::StatusType s1 = p1->Status();
	const Download::StatusType s2 = p2->Status();

	if(s1 == Download::DONE || s1 == Download::ERROR || s1 == Download::CANCELED || s1 == Download::MOVE || s1 == Download::HASH)
		return true;

	if(s1 == Download::TRANSFER && (s2 == Download::TRANSFER || s2 == Download::QUEUED) && p1->Priority() >= p2->Priority())
		return true;

	if((s1 == Download::TRANSFER || s1 == Download::QUEUED) && (s2 == Download::TRANSFER || s2 == Download::QUEUED))
		return p1->Priority() > p2->Priority();

	return false;
}

DownloadManager::DownloadManager()
{
}

void DownloadManager::RearrangeDownloads()
{
	std::stable_sort(dlqueue_.begin(), dlqueue_.end(), CompareDownloads);

	uint activeCount = settings.net.max_files;
	for(size_t i = 0; i < dlqueue_.size(); ++i)
	{
		Download::StatusType st = dlqueue_[i]->Status();
		if(activeCount > 0 && st == Download::QUEUED)
		{
			dlqueue_[i]->Resume();
			--activeCount;
		}
		else if (st == Download::TRANSFER)
		{
			if(activeCount > 0)
				--activeCount;
			else
				dlqueue_[i]->SetQueued();
		}
	}	
}

void DownloadManager::OnSettingsUpdated()
{
	MLock lock(mx_);
	RearrangeDownloads();
}

int DownloadManager::CountDownloads()
{
	MLock lock(mx_);
	return downloads_.size();
}

int DownloadManager::CountDownloaders()
{
	return Downloader::Count();
}

std::vector<ID> DownloadManager::GetIds()
{
	std::vector<ID> ids;
	MLock lock(mx_);
	for(DownloadsType::iterator i = downloads_.begin(); i != downloads_.end(); ++i)
		ids.push_back(i->first);
	return ids;
}

bool DownloadManager::GetDownloadInfo(ID id, DownloadInfo& info)
{
	MLock lock(mx_);
	DownloadsType::iterator i = downloads_.find(id);
	if(i != downloads_.end())
		i->second->GetInfo(info);
	return i != downloads_.end();
}

uint DownloadManager::CreateDownload(DownloadRequest rq)
{
	const byte defaultPriority = 2;

	if(!rq.bp.Empty()) 
		Hashes::DecomposeBP(rq.bp, rq.sha1, rq.ttr);

	if( rq.sha1.Empty() && rq.md5.Empty() && rq.ttr.Empty() && rq.ed2k.Empty() )
		return INVALID_ID;

	MLock lock (mx_);
	for(DownloadsType::iterator i = downloads_.begin(); i != downloads_.end(); ++i)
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
		return INVALID_ID;
	}

	ID id = GenID();
	downloads_[id] = p;
	dlqueue_.push_back(p);
	p->SetQueued();
	p->SetPriority(defaultPriority);
	RearrangeDownloads();
	
	return id;
}

bool DownloadManager::Cancel(uint id)
{
	MLock lock(mx_);
	if(downloads_.find(id) == downloads_.end()) 
		return false;

	Download* p = downloads_[id];
	p->SetCanceled();
	downloads_.erase(id);
	for(size_t i = 0; i < dlqueue_.size(); ++i)
	       if(dlqueue_[i] == p)
	       {
			dlqueue_.erase(dlqueue_.begin() + i);
			break;
	       }		
	return true;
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
		if(p->Status() != Download::PAUSED)
			p->SetQueued();
		downloads_[GenID()] = p;
		dlqueue_.push_back(p);
	
	}	
	RearrangeDownloads();
	verb.bas << ToString(downloads_.size()) << " download(s) created." << verb.flush;
		
}

bool DownloadManager::Pause(ID id)
{
	MLock lock(mx_);

	if(downloads_.find(id) == downloads_.end()) 
		return false;

	downloads_[id]->SetPaused();
	RearrangeDownloads();

	return true;
}

bool DownloadManager::Resume(ID id)
{
	MLock lock(mx_);

	if(downloads_.find(id) == downloads_.end()) 
		return false;

	downloads_[id]->Resume();
	RearrangeDownloads();

	return true;
}

void DownloadManager::Shutdown()
{
	MLock lock(mx_);
	for(DownloadsType::iterator i = downloads_.begin(); i != downloads_.end(); ++i) 
	{
		i->second->Save();
		i->second->SetStopped();
	}
}

void DownloadManager::Tic()
{
	MLock lock(mx_);

	for(size_t i = 0; i < dlqueue_.size();)
	{
		Download* p = dlqueue_[i];

		p->Tic();

		const Download::StatusType st = p->Status();
		
		if(st == Download::QUEUED || st == Download::STOPPED || st == Download::PAUSED)
			break;

		switch(st) 
		{
			case Download::DONE: 
			{
				DownloadInfo inf;
				p->GetInfo(inf);
				statisticsManager.AddDownloaded(inf.file_name, FileSize(settings.general.complete_folder + "/" + inf.file_name));
			}
			case Download::ERROR: 
				p->SetStopped();
			case Download::CANCELED:
			{
				for(DownloadsType::iterator iMap = downloads_.begin(); iMap != downloads_.end(); ++iMap)
					if(iMap->second == p)
					{
						downloads_.erase(iMap);
						break;
					}

				dlqueue_.erase(dlqueue_.begin() + i);
				delete p;

				RearrangeDownloads();
				break;
			}
			default: ++i;
		}
	}
}

bool DownloadManager::SetPriority(ID id, byte priority)
{
	MLock lock(mx_);
	DownloadsType::iterator i = downloads_.find(id);
	if(i != downloads_.end())
	{
		i->second->SetPriority(priority);
		RearrangeDownloads();
	}

	return i != downloads_.end();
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
	MLock lock(mx_);
	
	DownloadsType::iterator i = downloads_.begin();
	while(i != downloads_.end() && !i->second->HandleGIV(guid, p_askt)) 
		++i;
	
	return i != downloads_.end();
}

