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

void Download::SetHostMaxDownloaders(const address4& addr, int max)
{
	MLock lock(mx_data);
	sources[addr].max_downloads = max;
}

Download::~Download()
{
	PartialFile::Close();

	assert(downloaders.empty());
	search_manager.Remove(search_guid);
}

Download::Download(DownloadManager* p_dm)
{
	p_downloadmgr = p_dm;
	id = GenID();
	period_connect_sources.Set(10 * 1000); //10 sec
	period_save.Set(60 * 1000); //1 minute
	search_active = false;
	search_timeline = 0;
	SetStatus(SUSPEND);
}

bool Download::Create(const HashSHA1* p_sha1, const HashTTR* p_ttr, const HashED2K* p_ed2k, 
			  const HashMD5* p_md5, int64 sz)
{
	if(p_sha1) AddHash(*p_sha1);
	if(p_ttr) AddHash(*p_ttr);
	if(p_ed2k) AddHash(*p_ed2k);
	if(p_md5) AddHash(*p_md5);
	
	//Selecting name
	if(!sha1.IsEmpty()) file_name = "sha1_" + sha1.GetBase32();
	else if(!ttr.IsEmpty()) file_name = "ttr_" + ttr.GetBase32();
	else if(!ed2k.IsEmpty()) file_name = "ed2k_" + ed2k.GetHex();
	else if(!md5.IsEmpty()) file_name = "md5_" + md5.GetHex();
	assert(!file_name.empty());
	
	return PartialFile::Create(file_name, sz);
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
	if(!PartialFile::Open(fname, AsyncFile::READ | AsyncFile::WRITE)) return false;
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
				preffered_name = s.substr(6);
	
		}
		f.close();
		//verb_str += "   loaded names: " + itos(names.size()) + "\n";
		//verb_str += "   loaded sources: " + itos(sources.size()) + "\n";
	}
	return true;
}

void Download::AddSource(const address4& addr)
{
	SourceHost sh;
	sh.address = addr;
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
	status = ACTIVE;
	if(!Complete()) {
		ConnectSources();
		StartSearch();
	}
}

Download::SourceHost::SourceHost()
{
	max_downloads = 1;
	downloads = 0;
	banned = false;
	try_after = 0;
}


void Download::ConnectSources()
{
	int count = 0;
	std::map<address4, SourceHost>::iterator i;
	MLock lock(mx_data);
	for(i = sources.begin(); i != sources.end() && traf_manager.AllowDownload() && Downloader::Count() < settings.net.max_downloads && !Complete();) {
		//FIXME make nice multiple connections
		if(i->second.try_after < time(0) && !i->second.banned && i->second.downloads < 1 + 0*i->second.max_downloads) {
			i->second.downloads++;
			
			MLock lock_net(mx_net);
			downloaders.push_back(new Downloader(this, i->first));
			
			count++;
			if(i->second.downloads >= i->second.max_downloads) i++;
			
		}
		else i++;
	}
	verb.bas << itos(count) << " downloader(s) created" << verb.flush;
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
	assert(sources[p->Address()].downloads > 0);
	sources[p->Address()].downloads--;
	sources[p->Address()].try_after = time(0) + (p->retry_after ? p->retry_after : 180);
	if(p->retry_after) verb.adv << AddrToStr(p->Address()) << " will retry download in " << p->retry_after << verb.flush;
	//delete(p);
}

void Download::Tic()
{
//	MLock lock(mx);
	if(status == ACTIVE) {
	
		if(search_active) {
			//get results
			SearchResults results;
			search_manager.DumpResults(search_guid, results);
			for(SearchResults::const_iterator i = results.begin(); i != results.end(); i++) {
				AddSource(i->sender_address, i->sender_guid, i->hubs);
				if(!i->hit.dn.empty()) AddName(i->hit.dn);
				AddHash(i->hit.ttr);
				AddHash(i->hit.sha1);
				AddHash(i->hit.md5);
				AddHash(i->hit.ed2k);
//				UpdateFileSize(i->hit.size);
			}
		
		}
		
		if(search_timeline < time(0)) {
			if(search_active) StopSearch();
			else StartSearch();
		}
	
		if(NeedDownloaders() && period_connect_sources.Set()) {
			verb.bas << "Creating more downloaders." << verb.flush;
			ConnectSources();
		}
	
		if(period_save.Set()) Save();
	
	//TRACE("LOCK in Tic()");
	
		MLock lock(mx_net);
		if(Verified()) {
			TerminateAllDownloaders();
			//PartialFile::Close();
			status = MOVING;
			Move(settings.general.complete_folder + "/" + GetName());
			//PartialFile::RequestMove(settings.general.incomplete_folder + "/" + file_name, 
			//			 settings.general.complete_folder + "/" + GetName(), this);
		}
	}
	
	std::vector<Downloader*>::iterator i;
		
	//Let everyone to do something
	for(i = downloaders.begin(); i != downloaders.end(); i++)
		(*i)->Tic();
		
	//Delete closed sockets
	for(i = downloaders.begin(); i != downloaders.end();) {
//			verb.adv << "TIC: Deleting downloader " << IpToStr((*i)->GetHostIp()) << verb.flush;
		if((*i)->IsClosed()) {
			if( (*i)->CloseReason() == Downloader::CONNECT_TIMEOUT ) {
				//let's push it
				assert(sources.find((*i)->Address()) != sources.end());
				const SourceHost& src = sources[(*i)->Address()];
				if(!src.hubs.empty()) {
					verb.adv << "Failed to connect to " << AddrToStr(src.address) <<
							" to download file. Pushing." << verb.flush;
					p_downloadmgr->RequestPush(src.guid, *src.hubs.begin());
				}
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
		
		if(status == ACTIVE) {
			dl.sha1 = sha1;
			dl.ttr = ttr;
	
			if(NeedTigerTree() && !ttr.IsEmpty()) {
				dl.task = Downloader::TIGER;
				task = true; //Valid task (getting tiger)
			}
			else if(!Complete()) { //need downloaders
				std::map<int64, int64> ranges = dl.GetRanges(); //If downloader has only part of file
				dl.task = Downloader::FILE;
		
				if(ranges.empty()){//Can request any range
					//if(GetUnavailable(dl.offset, dl.length, 100 * 1024)) task = true;
					task = RequestEmptyFragment(dl.fragment);
					//std::cout << dl.offset << " - "<<dl.length << " / "<<Size() << std::endl;
				}
				else {
					
					//TODO make it =)
					/*
					//Selecting range that downloader has, but we don't
					std::map<int64, int64>::iterator itr;
			
					for(itr = ranges.begin(); itr != ranges.end() && !task; itr++) {
						const int part_size = 1024 * 100;
						for(int64 i = itr->first; i < itr->second && !task; i += part_size) {
							int len = MIN(part_size, itr->second - i);
							assert(len > 0);
							if(!IsPresent(i, len)) { //Found needed part
								dl.offset = i;
								dl.length = len;
								task = true;
							}
						}
					}
					*/
				}
			}
		}
		if(task) dl.BeginRequest();
		else dl.Close();	
	}
	
	if(status == MOVING && !Moving()) { //moved
		if(IsFileExists(DownloadInfoName(file_name) + ".inf"))
			unlink((DownloadInfoName(file_name) + ".inf").c_str());
		if(IsFileExists(DownloadInfoName(file_name) + ".tt"))
			unlink((DownloadInfoName(file_name) + ".tt").c_str());
		if(IsFileExists(DownloadInfoName(file_name) + ".map"))
			unlink((DownloadInfoName(file_name) + ".map").c_str());
		status = FINISHED;
	}
	//TRACE("UNLOCK in Tic()");

	
}

void Download::SetStatus(status_t s)
{
	status = s;
}

bool Download::HandleGIV(const GUID& guid, AsyncSocket* p_askt)
{
	if(status != ACTIVE || Complete()) return false;
	
	MLock lock(mx_data);
	
	std::map<address4, SourceHost>::iterator i = sources.begin();
	
	while(i != sources.end() && i->second.guid != guid) i++;
	
	if(i != sources.end()) {
		if(i->second.downloads < i->second.max_downloads && 
		  traf_manager.AllowDownload() && 
		  Downloader::Count() < settings.net.max_downloads &&
		  !Complete()) 
		{
			verb.adv << "Connected to " << AddrToStr(i->first) << " indirectly. IP: " <<
					IpToStr(p_askt->GetHostIp()) << verb.flush;
			i->second.downloads++;
			Downloader* p = new Downloader(this, i->first, p_askt);
			MLock lock_net(mx_net);
			downloaders.push_back(p);
			lock.Unlock();
			//OnIdleDownloader(p);
		}
		//TRACE("UNLOCK in HandleGIV");
		return true; //Handled anyway
	}
	else {
		//TRACE("UNLOCK in HandleGIV");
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
	return status == FINISHED;
}

void Download::OnReceived(Downloader* p_dl, const byte* buf, int64 len, int64 offset, int64 total)
{
	if(status != ACTIVE || PartialFile::Complete()) return;
	
	if(AsyncFile::Size() == 0) {
		verb.fix << "Download::OnReceived: got some data, but file size is unknown. Dropping." << verb.flush;
		return;
	}
	assert(Write(buf, offset, len, total) > 0);
}

void Download::OnTiger(Downloader* p_dl, const byte* p_buf, int len)
{
	if(!NeedTigerTree() || status != ACTIVE) return;
	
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
	
	assert(Size() > 0);
	
	TigerTree tiger;
	tiger.Create(AsyncFile::Size(), height);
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
	SetTigerTree(tiger);
}


bool Download::Cancel()
{
	if(status == MOVING) 
		return false;
	
	MLock lock(mx_net);
	
	TerminateAllDownloaders();
	
	Close();
	
	unlink((settings.general.incomplete_folder + "/" + file_name).c_str());
	if(IsFileExists(DownloadInfoName(file_name) + ".inf"))
		unlink((DownloadInfoName(file_name) + ".inf").c_str());
	if(IsFileExists(DownloadInfoName(file_name) + ".tt"))
		unlink((DownloadInfoName(file_name) + ".tt").c_str());
	if(IsFileExists(DownloadInfoName(file_name) + ".map"))
		unlink((DownloadInfoName(file_name) + ".map").c_str());
	
	status = FINISHED;
}

bool Download::IsRequiredRange(int64 offset, int64 length)
{
	if(offset + length > Size() || length < 1) return false;
	
	return !IsPresent(offset, length);
}
void Download::StartSearch()
{
//	assert(!search_active);
	search_active = true;
	search_timeline = time(0) + 300; //300 seconds
	
	SearchDescriptor descr;
	descr.sha1 = sha1;
	descr.ttr = ttr;
	descr.md5 = md5;
	descr.ed2k = ed2k;
	descr.bp = bp;
	search_guid = search_manager.Create(descr, true);
}

void Download::StopSearch()
{
	//assert(search_active);
	search_active = false;
	search_timeline = time(0) + 600; //600 seconds
	search_manager.Remove(search_guid);
	
}

DownloadInfo Download::GetInfo()
{
	DownloadInfo inf;
	inf.file_name = GetName();
	inf.file_size = Size();
	MLock lock(mx_net);
	inf.downloaders = downloaders.size();
	inf.avr_in = 0;
	std::vector<Downloader*>:: iterator i;
	for(i = downloaders.begin(); i != downloaders.end(); i++) 
		inf.avr_in += (*i)->GetAvrIn();
	inf.progress = Progress();
	inf.id = id;
	inf.paused = status == SUSPEND;
	inf.total_sources = sources.size();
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
	inf.tiger = !NeedTigerTree();
	GetNames(inf.names);
	GetSources(inf.sources);
	inf.chunks = FileMap::Get();
	//const FileMap* p_map = p_partial->GetMap();
//	std::copy(GetFileMap(), GetFileMap() + FileMap::Size(), std::back_inserter(inf.file_map));
//	std::copy(GetValidMap(), GetValidMap() + FileMap::Size(), std::back_inserter(inf.valid_map));
	inf.valid_min = MinimalRange();
	inf.chunk_size = ChunkSize();
	
	return inf;
	
}

std::string Download::GetName()
{
	if(!preffered_name.empty()) return preffered_name;
	return names.empty() ? file_name : *names.begin();
}

bool Download::Pause()
{
	if(status == ACTIVE) {
		mx_net.Lock();
		status = SUSPEND;
		TerminateAllDownloaders();
		mx_net.Unlock();
		Save();
		StopSearch();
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
		
	if(!sha1.IsEmpty()) f << "sha1:" << sha1.GetHex() << std::endl;
	if(!md5.IsEmpty()) f << "md5:" << md5.GetHex() << std::endl;
	if(!ttr.IsEmpty()) f << "ttr:" << ttr.GetHex() << std::endl;
	if(!ed2k.IsEmpty()) f << "ed2k:" << ed2k.GetHex() << std::endl;
		
	if(!preffered_name.empty())
		f << "pname:" << preffered_name << std::endl;
	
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

bool Download::SetPreferredName(const std::string& str)
{
	if(ValidFileName(str)) {
		preffered_name = str;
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

void Download::UpdateFileSize(int64 sz)
{
	//UpdateSize(sz);
}


