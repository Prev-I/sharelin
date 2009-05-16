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

const time_t SEARCH_DURATION = 3 * 60;
const time_t SEARCH_INTERVAL = 3 * 60;
const time_t PERIOD_SOURCES = 10;
const time_t PERIOD_SAVE = 60;
const int MAX_FAILURES = 3;

void Download::SetHostMaxDownloaders(const address4& addr, int max)
{
	MLock lock(mx_data);
	sources[addr].max_downloads = max;
}

Download::~Download()
{
	if(p_file) p_file->Close();

	assert(downloaders.empty());
	//search_manager.Remove(search_guid);
	StopSearch();
}

Download::Download(DownloadManager* p_dm)
{
	p_downloadmgr = p_dm;
	id = GenID();
//	period_connect_sources.Set(10 * 1000); //10 sec
//	period_save.Set(60 * 1000); //1 minute
	time_search = 0;
	time_save = 0;
	time_sources = 0;
	p_file = new PartialFile;
	SetStatus(INIT);
}

bool Download::Create(const DownloadRequest& rq)
{
	sha1 = rq.sha1;
	ttr = rq.ttr;
	ed2k = rq.ed2k;
	md5 = rq.md5;
	
	base_name = rq.base_name;
	for(std::map<address4, std::string>::const_iterator i = rq.sources.begin(); i != rq.sources.end(); i++)
		AddSource(i->first, i->second);
	
	//Selecting name
	if(!sha1.IsEmpty()) file_name = "sha1_" + sha1.GetBase32();
	else if(!ttr.IsEmpty()) file_name = "ttr_" + ttr.GetBase32();
	else if(!ed2k.IsEmpty()) file_name = "ed2k_" + ed2k.GetHex();
	else if(!md5.IsEmpty()) file_name = "md5_" + md5.GetHex();
	else return false;
	
	if(base_name.empty()) base_name = file_name;
	
	//assert(rq.size);
	
	return p_file->Create(file_name, rq.size);
}
	
std::string Download::MapFileName()
{
	return settings.general.incomplete_folder + "/inf/" + file_name + ".map";
}

std::string Download::TigerFileName()
{
	return settings.general.incomplete_folder + "/inf/" + file_name + ".tt";
}

bool Download::Load(const std::string& fname)
{
	if(!p_file->Open(fname, AF_READ | AF_WRITE)) {
		SetStatus(ERROR);
		return false;
	}
	
/*	if(FileMap::Load(FileMapName(), AsyncFile::Size()))
		verb.dev << "Loaded file map for: " << fname << verb.flush;
	else 
		verb.dev << "Can't load file map for: " << fname << verb.flush;*/
	//	verbose.Print("FileMap
	file_name = fname;
	
	if(fname.find("sha1_") == 0) sha1.SetFromBase32(fname.substr(5));
	else if(fname.find("md5_") == 0) md5.SetFromBase32(fname.substr(4));
	else if(fname.find("ttr_") == 0) ttr.SetFromBase32(fname.substr(4));
	else if(fname.find("ed2k_") == 0) ed2k.SetFromHex(fname.substr(5));
	
	std::string inf_path_name = settings.general.incomplete_folder + "/inf/" + fname;	
	if( IsFileExists(inf_path_name + ".inf") ) {
		std::string s;
		std::ifstream f( (inf_path_name + ".inf").c_str() );
		while(f) {
			getline(f, s);
			s=Trim(s);
			if(s.empty()) continue;
			else if(s.find("sha1:") == 0 && s.size() == 37) 
				sha1.SetFromHex(s.substr(4));
			else if(s.find("md5:") == 0 && s.size() == 36) 
				md5.SetFromHex(s.substr(4));
			else if(s.find("ed2k:") == 0 && s.size() == 37) 
				ed2k.SetFromHex(s.substr(5));
			else if(s.find("ttr:") == 0 && s.size() == 52) 
				ttr.SetFromHex(s.substr(4));
			else if(s.find("name:") == 0)
				AddName(s.substr(5));
			else if(s.find("src:") == 0)
				AddSource(address4(s.substr(4)));
			else if(s.find("pname:") == 0)
				base_name = s.substr(6);
			else if(s == "status: suspended")
				status = PAUSE;
	
		}
		f.close();
		//verb_str += "   loaded names: " + itos(names.size()) + "\n";
		//verb_str += "   loaded sources: " + itos(sources.size()) + "\n";
	}
	return true;
}

void Download::AddSource(const address4& addr, const std::string& uri)
{
	SourceHost sh;
	sh.address = addr;
	sh.uri = uri;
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

HashSHA1 Download::GetSHA1()
{
	return sha1;
}

HashMD5 Download::GetMD5()
{
	return md5;
}

HashTTR Download::GetTTR()
{
	return ttr;
}

HashED2K Download::GetED2K()
{
	return ed2k;
}

void Download::Start()
{
	verb.bas << "Starting download of: " + file_name << verb.flush;
	//verbose.Print("SHA1: " + sha1.GetBase32());
	verb.bas << "Names: " << itos(names.size()) << verb.flush;
	verb.bas << "Sources: " << itos(sources.size()) << verb.flush;
	search_active = false;
	if(status == INIT || status == PAUSE) 
		SetStatus( p_file->Size() ? ACTIVE : GATHER );
	Save();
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
	for(i = sources.begin(); i != sources.end() && traf_manager.AllowDownload() && Downloader::Count() < settings.net.max_downloads && NeedDownloaders() && count < 15;) {
		//FIXME make nice multiple connections
		if(i->second.try_after < time(0) && !i->second.banned && i->second.downloads < 1 + 0*i->second.max_downloads) {
			i->second.downloads++;
			i->second.try_after = time(0) + 5 * 60;
			
			MLock lock_net(mx_net);
			downloaders.push_back(new Downloader(this, i->first));
			
			count++;
			if(i->second.downloads >= i->second.max_downloads) i++;
			
		}
		else i++;
	}
	verb.dev << itos(count) << " downloader(s) created" << verb.flush;
}

void Download::AddSource(const SourceHost& src)
{
	MLock lock(mx_data);
	std::map<address4, SourceHost>::iterator i = sources.find(src.address);
	if(i == sources.end()) 
		sources[src.address] = src;
	else {
		if(!src.hubs.empty()) sources[src.address].hubs = src.hubs;
		if(src.guid) sources[src.address].guid = src.guid;
	}
	
}

void Download::DetachDownloader(Downloader* p)
{
	if( p->CloseReason() == Downloader::NOFILE || sources[p->Address()].failures >= MAX_FAILURES) 
		sources.erase(p->Address());
	else {
		assert(sources[p->Address()].downloads > 0);
		sources[p->Address()].downloads--;
		sources[p->Address()].try_after = time(0) + (p->retry_after ? p->retry_after : 180);
		if(p->retry_after) verb.adv << AddrToStr(p->Address()) << " will retry download in " << p->retry_after << verb.flush;
	}
	//delete(p);
}

void Download::OnSearchResult(const SearchResult& result)
{
	if(status != GATHER && status != ACTIVE) return;
	
	AddSource(result.sender_address, result.sender_guid, result.hubs);
	if(!result.hit.dn.empty()) AddName(result.hit.dn);
	AddHash(result.hit.ttr);
	AddHash(result.hit.sha1);
	AddHash(result.hit.md5);
	AddHash(result.hit.ed2k);
	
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
				assert(sources.find((*i)->Address()) != sources.end());
				SourceHost& src = sources[(*i)->Address()];
				src.failures++;
				if(!src.hubs.empty() && src.failures < MAX_FAILURES) {
					verb.adv << "Failed to connect to " << AddrToStr(src.address) <<
							" to download file. Pushing." << verb.flush;
					p_downloadmgr->RequestPush(src.guid, *src.hubs.begin());
				}
			} else {
				sources[(*i)->Address()].failures = 0;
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
		
		dl.sha1 = sha1;
		dl.ttr = ttr;
	
		if(p_file->NeedTigerTree() && dl.HasTiger()) {
			dl.task = Downloader::TIGER;
			task = true; //Valid task (getting tiger)
		} else if( NeedDownloaders() ) {
			if(dl.file_uri.empty()) {
				mx_data.Lock();
				dl.file_uri = sources[dl.Address()].uri;
				mx_data.Unlock();
			
				if(dl.file_uri.empty()) {
					if(!sha1.IsEmpty()) dl.file_uri = "/uri-res/N2R?urn:sha1:" + sha1.GetBase32();
					else if(!ttr.IsEmpty()) dl.file_uri = "/uri-res/N2R?urn:ttr:" + ttr.GetBase32();
					else if(!md5.IsEmpty()) dl.file_uri = "/uri-res/N2R?urn:md5:" + md5.GetHex();
					else if(!ed2k.IsEmpty()) dl.file_uri = "/uri-res/N2R?urn:ed2k:" + ed2k.GetHex();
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
					
				if(Since(time_save) > PERIOD_SAVE) {
					time_save = time(0);
					Save();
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
						p_file->Validate(sha1, ttr, md5, ed2k);
						break;
				}
			}
		}
		break;
		
		case MOVE: {
			if( !p_file->Moving() ) {
				if(IsFileExists(DownloadInfoName(file_name) + ".inf"))
					unlink((DownloadInfoName(file_name) + ".inf").c_str());
				if(IsFileExists(DownloadInfoName(file_name) + ".tt"))
					unlink((DownloadInfoName(file_name) + ".tt").c_str());
				if(IsFileExists(DownloadInfoName(file_name) + ".map"))
					unlink((DownloadInfoName(file_name) + ".map").c_str());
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
	
	std::map<address4, SourceHost>::iterator i = sources.begin();
	
	while(i != sources.end() && i->second.guid != guid) i++;
	
	if(i != sources.end()) {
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
	
	verb.dev << "Got tiger tree. Nodes:" << itos(len/24) << " c_height:" << itos(height) << " c_nodes:" << itos(nodes) << verb.flush;
	
	//assert(Size() > 0);
	
	TigerTree tiger;
	tiger.Create(p_file->Size(), height);
	tiger.Set(p_buf, len);
	PrintHex(ttr.Get(), 24); std::cout << std::endl;
	PrintHex(p_buf, 24); 
	std::cout << tiger.Validate() << std::endl;
	assert(ttr.IsEmpty() == false);
	if(memcmp(p_buf, ttr.Get(), 24) || !tiger.Validate()) {
		verb.fix << "Tiger tree is invalid" << verb.flush;
		//tiger_tree.Clear();
		return;
	}
	verb.dev << "Tiger tree is valid" << verb.flush;
	PrintHex(ttr.Get(), 24);
	p_file->SetTigerTree(tiger);
}


bool Download::Cancel()
{
	if(status == MOVE) 
		return false;
	
	MLock lock(mx_net);
	
	TerminateAllDownloaders();
	
	if(p_file) p_file->Close();
	
	unlink((settings.general.incomplete_folder + "/" + file_name).c_str());
	if(IsFileExists(DownloadInfoName(file_name) + ".inf"))
		unlink((DownloadInfoName(file_name) + ".inf").c_str());
	if(IsFileExists(DownloadInfoName(file_name) + ".tt"))
		unlink((DownloadInfoName(file_name) + ".tt").c_str());
	if(IsFileExists(DownloadInfoName(file_name) + ".map"))
		unlink((DownloadInfoName(file_name) + ".map").c_str());
	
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
			descr.sha1 = sha1;
			descr.ttr = ttr;
			descr.md5 = md5;
			descr.ed2k = ed2k;
			descr.bp = bp;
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
	inf.total_sources = sources.size();
	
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
//	MLock lock1(mx_data);
	MLock lock2(mx_net);
	inf.sha1 = sha1;
	inf.ttr = ttr;
	inf.md5 = md5;
	inf.ed2k = ed2k;
	inf.tiger = !p_file->NeedTigerTree();
	GetNames(inf.names);
	GetSources(inf.sources);
	inf.chunks = p_file->FileMap::Get();
	//const FileMap* p_map = p_partial->GetMap();
//	std::copy(GetFileMap(), GetFileMap() + FileMap::Size(), std::back_inserter(inf.file_map));
//	std::copy(GetValidMap(), GetValidMap() + FileMap::Size(), std::back_inserter(inf.valid_map));
	inf.valid_min = p_file->MinimalRange();
	
	return inf;
	
}

std::string Download::GetName()
{
	if(!base_name.empty()) return base_name;
	return names.empty() ? file_name : *names.begin();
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
		Save();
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
		sources[(*i)->Address()].downloads--;
		mx_data.Unlock();
		
		(*i)->Close();
		delete *i;
	}
	downloaders.clear();
}

bool Download::Save()
{
	MLock lock(mx_data);
	std::ofstream f(DownloadInfoName(file_name + ".inf").c_str());
	if(!f.good()) return false;
	if(status == PAUSE) f << "status: suspended" << std::endl;
	if(!sha1.IsEmpty()) f << "sha1:" << sha1.GetHex() << std::endl;
	if(!md5.IsEmpty()) f << "md5:" << md5.GetHex() << std::endl;
	if(!ttr.IsEmpty()) f << "ttr:" << ttr.GetHex() << std::endl;
	if(!ed2k.IsEmpty()) f << "ed2k:" << ed2k.GetHex() << std::endl;
		
	if(!base_name.empty())
		f << "pname:" << base_name << std::endl;
	
	for(std::set<std::string>::iterator i = names.begin(); i != names.end(); i++) 
		f << "name:" << *i << std::endl;
		
	for(std::map<address4, SourceHost>::iterator i = sources.begin(); i != sources.end(); i++) 
		f << "src:" << AddrToStr(i->first) << std::endl;
	
	f.close();
	
	return true;
}

void Download::AddHash(const HashSHA1& hash)
{
	if(hash.IsEmpty() || !sha1.IsEmpty()) return;
	MLock lock(mx_data);
	sha1 = hash;
	if(!sha1.IsEmpty() && !ttr.IsEmpty() && bp.IsEmpty()) bp.Set(sha1, ttr);
}

void Download::AddHash(const HashTTR& hash)
{
	if(hash.IsEmpty() || !ttr.IsEmpty()) return;
	MLock lock(mx_data);
	ttr = hash;
	if(!sha1.IsEmpty() && !ttr.IsEmpty() && bp.IsEmpty()) bp.Set(sha1, ttr);
}

void Download::AddHash(const HashMD5& hash)
{
	if(hash.IsEmpty() || !md5.IsEmpty()) return;
	MLock lock(mx_data);
	md5 = hash;
}

void Download::AddHash(const HashED2K& hash)
{
	if(hash.IsEmpty() || !ed2k.IsEmpty()) return;
	MLock lock(mx_data);
	ed2k = hash;
}

bool Download::SetBaseName(const std::string& str)
{
	if(ValidFileName(str)) {
		base_name = str;
		return true;
	}
	return false;
}

void Download::AddName(const std::string& str)
{
	if(str.empty()) return;
	if(!ValidFileName(str)) return;
	MLock lock(mx_data);
	names.insert(str);
}

void Download::AddBan(const address4& addr)
{
	SourceHost sh;
	sh.address = addr;
	sh.banned = true;
	AddSource(sh);
}

void Download::GetSources(std::vector<address4>& vec)
{
	MLock lock(mx_data);
	std::map<address4, SourceHost>::iterator i;
	for(i = sources.begin(); i != sources.end(); i++)
		if(!i->second.banned)
			vec.push_back(i->first);
}

void Download::GetBanned(std::vector<address4>& vec)
{
	MLock lock(mx_data);
	std::map<address4, SourceHost>::iterator i;
	for(i = sources.begin(); i != sources.end(); i++)
		if(i->second.banned)
			vec.push_back(i->first);
}

void Download::GetNames(std::vector<std::string>& vec)
{
	MLock lock(mx_data);
	std::set<std::string>::iterator i;
	for(i = names.begin(); i != names.end(); i++)
		vec.push_back(*i);
	
}

uint Download::GetID()
{
	return id;
}


