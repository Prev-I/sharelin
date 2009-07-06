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

#include <sys/types.h>
#include <sys/uio.h>
#include <unistd.h>
#include <iostream>
#include <string>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include "settings.h"
#include "downloader.h"
#include "thread.h"
#include "misc.h"
#include "verbose.h"
#include "download.h"
#include "asyncfile.h"
#include "trafmanager.h"
#include "downloadmanager.h"
#include "ttr.h"
#include "partialfile.h"
#include "tigertree.h"
#include <fstream>
#include "filemap.h"
#include "searchmanager.h"

extern Settings settings;
extern TrafManager traf_manager;
extern SearchManager search_manager;
extern ShareManager share_manager;

const time_t SEARCH_DURATION = 3 * 60;
const time_t SEARCH_INTERVAL = 3 * 60;
const time_t PERIOD_SOURCES = 10;
const time_t PERIOD_UPDATE = 30;
const int MAX_FAILURES = 3;

void Download::SetHostMaxDownloaders(const address4& addr, int max)
{
	MLock lock(mx_data);
	sources_[addr].max_downloads = max;
}

Download::~Download()
{
	if(p_file) p_file->Close();

	assert(downloaders.empty());
	StopSearch();
}

Download::Download(DownloadManager* p_dm)
{
	p_downloadmgr = p_dm;
	id = GenID();
	time_search = 0;
	time_update = 0;
	time_sources = 0;
	p_file = new PartialFile;
	SetStatus(INIT);
}

bool Download::Create(const DescriptiveFileInfo& rq)
{
	/*
	Temporary here we will construct SharedFile and add it to sharemanager. 
	In future it will be done in DownloadManager along with actual file creating.
	*/
	myfile_ = SharedFile(rq);
	myfile_.partial = true;
	
	//base_name = rq.base_name;
	for(int i = 0; i < rq.sources.size(); ++i)
		AddSource(rq.sources[i]);
	
	//Selecting name
	myfile_.actual_name = settings.general.incomplete_folder + "/";
	if(!myfile_.sha1.Empty()) myfile_.actual_name += "sha1_" + myfile_.sha1.Encode();
	else if(!myfile_.ttr.Empty()) myfile_.actual_name += "ttr_" + myfile_.ttr.Encode();
	else if(!myfile_.ed2k.Empty()) myfile_.actual_name += "ed2k_" + myfile_.ed2k.Encode();
	else if(!myfile_.md5.Empty()) myfile_.actual_name += "md5_" + myfile_.md5.Encode();
	else return false;
	
	if(myfile_.name.empty()) myfile_.name = RelativeName(myfile_.actual_name);
	
	//assert(rq.size);
	std::cout << myfile_.name << std::endl;
	std::cout << myfile_.actual_name << std::endl;
	std::cout << myfile_.size << std::endl;
	if(p_file->Create(myfile_.actual_name, myfile_.size))
	{
		share_manager.Add(myfile_);
		share_manager.Save();
		return true;
	}
	else return false;
}
	
std::string Download::MapFileName()
{
	return settings.general.incomplete_folder + "/inf/" + RelativeName(myfile_.actual_name) + ".map";
}

std::string Download::TigerFileName()
{
	return settings.general.incomplete_folder + "/inf/" + RelativeName(myfile_.actual_name) + ".tt";
}

bool Download::Load(const SharedFile& f)
{
	myfile_ = f;
	
	if(!p_file->Open(myfile_.actual_name, AF_READ | AF_WRITE)) {
		SetStatus(ERROR);
		return false;
	}
	
	for(int i = 0; i < myfile_.sources.size(); ++i)
		AddSource(myfile_.sources[i]);
	
	if(myfile_.paused) status = PAUSE;
	
	return true;
}

void Download::AddSource(const std::string& addr)
{
	SourceHost sh;
	std::string::size_type slash_pos = addr.find("/");
	if(slash_pos == std::string::npos)
		sh.address = address4(addr);
	else
	{
		sh.address = address4(addr.substr(0, slash_pos));
		sh.uri = addr.substr(slash_pos);
	}
	AddSource(sh);
}

void Download::AddSource(const address4& addr, const GUID& g, const std::vector<address4>& hubs)
{
	SourceHost sh;
	sh.address = addr;
	sh.guid = g;
	sh.hubs = hubs;
	AddSource(sh);
}

void Download::Start()
{
	verb.bas << "Starting download of: " + myfile_.name << verb.flush;
	verb.bas << "Names: " << ToString(myfile_.known_names.size()) << verb.flush;
	verb.bas << "Sources: " << ToString(sources_.size()) << verb.flush;
	search_active = false;
	if(status == INIT || status == PAUSE) 
		SetStatus( p_file->Size() ? ACTIVE : GATHER );
	myfile_.paused = false;
	UpdateShareManager();
}

bool Download::Paused() const
{
	return status == PAUSE;
}

Download::SourceHost::SourceHost()
{
	max_downloads = 1;
	downloads = 0;
	banned = false;
	try_after = 0;
	failures = 0;
}

void Download::ConnectSources()
{
	int count = 0;
	std::map<address4, SourceHost>::iterator i;
	MLock lock(mx_data);
	for(i = sources_.begin(); i != sources_.end() && traf_manager.AllowDownload() && Downloader::Count() < settings.net.max_downloads && NeedDownloaders() && count < 15;) {
		//FIXME make nice multiple connections
		if(i->second.try_after < uint(time(0)) && !i->second.banned && i->second.downloads < 1 + 0*i->second.max_downloads) {
			i->second.downloads++;
			i->second.try_after = time(0) + 5 * 60;
			
			MLock lock_net(mx_net);
			downloaders.push_back(new Downloader(this, i->first));
			
			count++;
			if(i->second.downloads >= i->second.max_downloads) i++;
			
		}
		else i++;
	}
	verb.dev << ToString(count) << " downloader(s) created" << verb.flush;
}

void Download::AddSource(const SourceHost& src)
{
	MLock lock(mx_data);
	std::map<address4, SourceHost>::iterator i = sources_.find(src.address);
	if(i == sources_.end()) 
		sources_[src.address] = src;
	else {
		if(!src.hubs.empty()) sources_[src.address].hubs = src.hubs;
		if(src.guid) sources_[src.address].guid = src.guid;
	}
	
}

void Download::UpdateShareManager()
{
	myfile_.sources.clear();
	for(Sources::iterator i = sources_.begin(); i != sources_.end(); i++)
		myfile_.sources.push_back( AddrToStr(i->first) + i->second.uri );
	share_manager.Update(myfile_);
}

void Download::DetachDownloader(Downloader* p)
{
	if( p->CloseReason() == Downloader::NOFILE || sources_[p->Address()].failures >= MAX_FAILURES) 
		sources_.erase(p->Address());
	else {
		assert(sources_[p->Address()].downloads > 0);
		sources_[p->Address()].downloads--;
		sources_[p->Address()].try_after = time(0) + (p->retry_after ? p->retry_after : 180);
		if(p->retry_after) verb.adv << AddrToStr(p->Address()) << " will retry download in " << p->retry_after << verb.flush;
	}
	//delete(p);
}

void Download::OnSearchResult(const SearchResult& result)
{
	if(status != GATHER && status != ACTIVE) return;
	
	AddSource(result.sender_address, result.sender_guid, result.hubs);
	
	if(!result.hit.dn.empty()) AddName(result.hit.dn);
	mx_data.Lock();
	if(myfile_.sha1.Empty()) myfile_.sha1 = result.hit.sha1;
	if(myfile_.ttr.Empty()) myfile_.ttr = result.hit.ttr;
	if(myfile_.md5.Empty()) myfile_.md5 = result.hit.md5;
	if(myfile_.ed2k.Empty()) myfile_.ed2k = result.hit.ed2k;
	
	if(!myfile_.sha1.Empty() && !myfile_.ttr.Empty() && myfile_.bp.Empty())
		myfile_.bp = Hashes::ComposeBP(myfile_.sha1, myfile_.ttr);
	mx_data.Unlock();
	
	if(p_file->Size() == 0 && result.hit.size) {
		verb.adv << "Got file size" << verb.flush;
		p_file->SetSize(result.hit.size);
		status = ACTIVE;
		
	}
}

bool Download::NeedDownloaders()
{
	return status == ACTIVE && (p_file->NeedDownloaders() || (p_file->NeedTigerTree() && tiger_downloaders < 5));
}

void Download::UpdateDownloaders() 
{
	std::vector<Downloader*>::iterator i;

	for(i = downloaders.begin(); i != downloaders.end(); i++) 
		(*i)->Tic();

	for(i = downloaders.begin(); i != downloaders.end();) {
		if((*i)->IsClosed()) {
			if( (*i)->CloseReason() == Downloader::CONNECT_TIMEOUT ) {
				//let's push it
				assert(sources_.find((*i)->Address()) != sources_.end());
				SourceHost& src = sources_[(*i)->Address()];
				src.failures++;
				if(!src.hubs.empty() && src.failures < MAX_FAILURES) {
					verb.adv << "Failed to connect to " << AddrToStr(src.address) <<
							" to download file. Pushing." << verb.flush;
					p_downloadmgr->RequestPush(src.guid, *src.hubs.begin());
				}
			} else {
				sources_[(*i)->Address()].failures = 0;
			}
			
			verb.dev << "TIC: Deleting downloader " << IpToStr((*i)->GetHostIp()) << verb.flush;
			
			mx_data.Lock();
			DetachDownloader(*i);
			mx_data.Unlock();
			
			delete *i;
			//KillDownloader(*i);
			i = downloaders.erase(i);
		}
		else if((*i)->IsQueued() && !NeedDownloaders()) {
			mx_data.Lock();
			DetachDownloader(*i);
			mx_data.Unlock();
			delete *i;
			i = downloaders.erase(i);
		}
		else i++;
	}
		
	//Distribute tasks
	for(i = downloaders.begin(); i != downloaders.end(); i++) {
		if( (*i)->Status() != Downloader::IDLE ) continue; //Only for idle downloaders
		
		Downloader& dl = **i;
		
		bool task = false; //No task
		
		dl.sha1 = myfile_.sha1;
		dl.ttr = myfile_.ttr;
	
		if(p_file->NeedTigerTree() && dl.HasTiger()) {
			dl.task = Downloader::TIGER;
			task = true; //Valid task (getting tiger)
		} else if( NeedDownloaders() ) {
			if(dl.file_uri.empty()) {
				mx_data.Lock();
				dl.file_uri = sources_[dl.Address()].uri;
				mx_data.Unlock();
				if(dl.file_uri.empty()) {
					if(!myfile_.sha1.Empty()) dl.file_uri = "/uri-res/N2R?urn:sha1:" + myfile_.sha1.Encode();
					else if(!myfile_.ttr.Empty()) dl.file_uri = "/uri-res/N2R?urn:ttr:" + myfile_.ttr.Encode();
					else if(!myfile_.md5.Empty()) dl.file_uri = "/uri-res/N2R?urn:md5:" + myfile_.md5.Encode();
					else if(!myfile_.ed2k.Empty()) dl.file_uri = "/uri-res/N2R?urn:ed2k:" + myfile_.ed2k.Encode();
				}
			}
				
			dl.task = Downloader::FILE;
				
			task = p_file->RequestEmptyFragment(dl.fragment);
		}
	
		if(task) dl.BeginRequest();
		else dl.Close();	
	}	
}

void Download::Tic()
{
	switch ( status ) {
		case GATHER: 
			DoSearch();	
			break;
		case ACTIVE: {
			if( p_file->Consistency() == PartialFile::INCOMPLETE ) {
				DoSearch();
					
				if( Since(time_sources) > PERIOD_SOURCES ) {
					time_sources = time(0);
					ConnectSources();
				}
					
				if(Since(time_update) > PERIOD_UPDATE) 
				{
					time_update = time(0);
					UpdateShareManager();
				}
					
				UpdateDownloaders();
			}
			else if ( !p_file->Busy() ) {
				search_manager.Detach(this); 
				TerminateAllDownloaders();
				
				switch( p_file->Consistency() ) {
					case PartialFile::VALID:
					case PartialFile::INVALID:
						SetStatus(MOVE);
						DoMove();
						break;
					case PartialFile::UNKNOWN:
						SetStatus(HASH);
						p_file->Validate(myfile_.sha1, myfile_.ttr, myfile_.md5, myfile_.ed2k);
						break;
				}
			}
		}
		break;
		
		case MOVE: {
			if( !p_file->Moving() ) {
				share_manager.Remove(myfile_.id); //temporary
				share_manager.Save();
				if(FileExists(DownloadInfoName(RelativeName(myfile_.actual_name)) + ".tt"))
					unlink((DownloadInfoName(RelativeName(myfile_.actual_name)) + ".tt").c_str());
				if(FileExists(DownloadInfoName(RelativeName(myfile_.actual_name)) + ".map"))
					unlink((DownloadInfoName(RelativeName(myfile_.actual_name)) + ".map").c_str());
				p_downloadmgr->AddCompleted(move_name);
				SetStatus(DONE);
			}
		}
		break;
		
		case HASH:
			if( !p_file->Busy() ) {
				SetStatus(MOVE);
				DoMove();
			}
			break;
		
		case PAUSE: break;
		case INIT: break;
		case ERROR: break;
		case DONE: break;
	}
	
}

void Download::DoMove()
{
	move_name = GetName();
	if(p_file->Consistency() == PartialFile::INVALID) move_name.insert(0, "CORRUPTED_");
	p_file->Move(settings.general.complete_folder + "/" + move_name);
}

void Download::SetStatus(status_t s)
{
	status = s;
}

bool Download::HandleGIV(const GUID& guid, AsyncSocket* p_askt)
{
	if( !NeedDownloaders() ) return false;
	
	MLock lock(mx_data);
	
	std::map<address4, SourceHost>::iterator i = sources_.begin();
	
	while(i != sources_.end() && i->second.guid != guid) i++;
	
	if(i != sources_.end()) {
		if(i->second.downloads < i->second.max_downloads && 
		  traf_manager.AllowDownload() && 
		  Downloader::Count() < settings.net.max_downloads &&
		  NeedDownloaders()) 
		{
			verb.adv << "Connected to " << AddrToStr(i->first) << " indirectly. IP: " <<
					IpToStr(p_askt->GetHostIp()) << verb.flush;
			i->second.downloads++;
			Downloader* p = new Downloader(this, i->first, p_askt);
			MLock lock_net(mx_net);
			downloaders.push_back(p);
			lock.Unlock();
		}
		return true; //Handled anyway
	}
	else {
		return false;
	}
	
	
}

void Download::GetDownloadersInfo(std::vector<DownloaderInfo>& vec)
{
	MLock lock(mx_net);
	
	for(std::vector<Downloader*>::iterator i = downloaders.begin(); i != downloaders.end(); i++){
		DownloaderInfo inf = (*i)->GetInfo();
		inf.file_name = GetName();
		vec.push_back(inf);
	}
}

bool Download::IsComplete()
{
	return status == DONE;
}

void Download::OnTiger(Downloader* p_dl, const byte* p_buf, int len)
{
	if( status != ACTIVE || !p_file->NeedTigerTree() ) return;
	
	if(len % 24) return; //bad len;
	
	int height = 1;
	int nodes = 1;
	int pwr = 1;
	while(nodes < len / 24) {
		height ++;
		pwr *= 2;
		nodes += pwr;
	}
	
	verb.dev << "Got tiger tree. Nodes:" << ToString(len/24) << " c_height:" << ToString(height) << " c_nodes:" << ToString(nodes) << verb.flush;
	
	//assert(Size() > 0);
	
	TigerTree tiger;
	tiger.Create(p_file->Size(), height);
	tiger.Set(p_buf, len);
	PrintHex(myfile_.ttr.Get(), 24); std::cout << std::endl;
	PrintHex(p_buf, 24); 
	std::cout << tiger.Validate() << std::endl;
	assert(myfile_.ttr.Empty() == false);
	if(memcmp(p_buf, myfile_.ttr.Get(), 24) || !tiger.Validate()) {
		verb.fix << "Tiger tree is invalid" << verb.flush;
		//tiger_tree.Clear();
		return;
	}
	verb.dev << "Tiger tree is valid" << verb.flush;
	PrintHex(myfile_.ttr.Get(), 24);
	p_file->SetTigerTree(tiger);
}


bool Download::Cancel()
{
	if(status == MOVE) 
		return false;
	
	share_manager.Remove(myfile_.id);
	share_manager.Save();
	
	MLock lock(mx_net);
	
	TerminateAllDownloaders();
	
	if(p_file) p_file->Close();
	
	std::cout << "removing: " << myfile_.actual_name << std::endl;
	unlink(myfile_.actual_name.c_str());
	if(FileExists(DownloadInfoName(RelativeName(myfile_.actual_name)) + ".tt"))
		unlink((DownloadInfoName(RelativeName(myfile_.actual_name)) + ".tt").c_str());
	if(FileExists(DownloadInfoName(RelativeName(myfile_.actual_name)) + ".map"))
		unlink((DownloadInfoName(RelativeName(myfile_.actual_name)) + ".map").c_str());
	
	status = DONE;
	
	return true;
}

void Download::DoSearch()
{
	if(search_active) {
		if(Since(time_search) > SEARCH_DURATION) 
			StopSearch();
	} else {
		if(Since(time_search) > SEARCH_DURATION + SEARCH_INTERVAL) {
			time_search = time(0); 
			SearchDescriptor descr;
			descr.sha1 = myfile_.sha1;
			descr.ttr = myfile_.ttr;
			descr.md5 = myfile_.md5;
			descr.ed2k = myfile_.ed2k;
			descr.bp = myfile_.bp;
			search_manager.Attach(this, descr, SEARCH_DURATION);
			search_active = true;
		}
	}
}

void Download::StopSearch()
{
	search_manager.Detach(this);
	search_active = false;
	
}

DownloadInfo Download::GetInfo()
{
	DownloadInfo inf;
	inf.file_name = GetName();
	inf.file_size = p_file->Size();
	GetDownloadersInfo(inf.downloaders_info);
	inf.avr_in = 0;
	inf.moving = p_file->Moving();
	inf.total_chunks = p_file->CountChunks();
	inf.missing_chunks = p_file->CountChunks(CS_INVALID | CS_EMPTY | CS_ACTIVE);
	inf.id = id;
	inf.paused = status == PAUSE;
	inf.total_sources = sources_.size();
	
	mx_net.Lock();
	inf.downloaders = downloaders.size();
	std::vector<Downloader*>:: iterator i;
	for(i = downloaders.begin(); i != downloaders.end(); i++) 
		inf.avr_in += (*i)->GetAvrIn();
	mx_net.Unlock();
	
	return inf;
}

DownloadInfoEx Download::GetInfoEx()
{
	DownloadInfoEx inf(GetInfo());
	MLock lock2(mx_net);
	inf.sha1 = myfile_.sha1;
	inf.ttr = myfile_.ttr;
	inf.md5 = myfile_.md5;
	inf.ed2k = myfile_.ed2k;
	inf.tiger = !p_file->NeedTigerTree();
	GetNames(inf.names);
	GetSources(inf.sources);
	inf.chunks = p_file->FileMap::Get();
	inf.valid_min = p_file->MinimalRange();
	
	return inf;
	
}

std::string Download::GetName()
{
	if(!myfile_.name.empty()) return RelativeName(myfile_.name);
	return myfile_.known_names.empty() ? RelativeName(myfile_.actual_name) : *myfile_.known_names.begin();
}

void Download::Stop() 
{
	if(status == ACTIVE || status == GATHER) {
		mx_net.Lock();
		status = PAUSE;
		TerminateAllDownloaders();
		mx_net.Unlock();
		StopSearch();
	}
}

bool Download::Pause()
{
	if(status == ACTIVE || status == GATHER) {
		Stop();
		myfile_.paused = true;
		UpdateShareManager();
		return true;
	}
	else
		return false;
	
}

void Download::TerminateAllDownloaders()
{
	std::vector<Downloader*>::iterator i;
	for(i = downloaders.begin(); i != downloaders.end(); i++) {
		mx_data.Lock();
		sources_[(*i)->Address()].downloads--;
		mx_data.Unlock();
		
		(*i)->Close();
		delete *i;
	}
	downloaders.clear();
}

void Download::AddName(const std::string& str)
{
	if(str.empty()) return;
	if(!ValidFileName(str)) return;
	MLock lock(mx_data);
	myfile_.known_names.insert(str);
}

void Download::GetSources(std::vector<address4>& vec)
{
	MLock lock(mx_data);
	std::map<address4, SourceHost>::iterator i;
	for(i = sources_.begin(); i != sources_.end(); i++)
		if(!i->second.banned)
			vec.push_back(i->first);
}

void Download::GetNames(std::vector<std::string>& vec)
{
	MLock lock(mx_data);
	std::set<std::string>::iterator i;
	for(i = myfile_.known_names.begin(); i != myfile_.known_names.end(); i++)
		vec.push_back(*i);
	
}

uint Download::GetID()
{
	return id;
}


