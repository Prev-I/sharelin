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
#include "tigertree.h"
#include <fstream>
#include "filemap.h"
#include "searchmanager.h"
#include "sharemanager.h"
#include <boost/algorithm/string.hpp>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "dlthread.h"

extern Settings settings;
extern TrafManager traf_manager;
extern SearchManager search_manager;
extern ShareManager share_manager;
extern DownloadManager download_manager;

const time_t SEARCH_DURATION = 3 * 60;
const time_t SEARCH_INTERVAL = 3 * 60;
const time_t PERIOD_SOURCES = 10;
const time_t PERIOD_SAVE = 30;
const int MAX_FAILURES = 3;

static DLThread dlthread;

bool CreateFile(const std::string& name)
{
	int fd = open(name.c_str(), O_CREAT | O_RDWR);
	if(fd < 0) return false;

	if(fchmod(fd, S_IRUSR | S_IWUSR) == -1) {
		close(fd);
		unlink(name.c_str());
		return false;
	}
	return true;
}

void Download::SetHostMaxDownloaders(const address4& addr, int max)
{
	MLock lock(mx_data_);
	sources_[addr].max_downloads = max;
}

Download::~Download()
{
	assert(downloaders_.empty());
	StopSearch();
}

Download::Download(const std::string& name)
{
	file_name_ = settings.general.incomplete_folder + "/" + name;
	inf_name_ = settings.general.incomplete_folder + "/inf/" + name + ".inf";
	std::string uri = name;
	boost::replace_first(uri, "_", ":");
	default_uri_ = "/uri-res/N2R?urn:" + uri;
	search_timestamp_ = 0;
	thread_jobs_ = 0;
	time_save_ = 0;
	time_sources_ = 0;
	file_size_ = 0;
	file_.reset(new AsyncFile);
	active_ = true;
	status_ = TRANSFER;
	file_map_ = FileMap::Ptr(new FileMap);
	tiger_.reset(new TigerTree);
}

void Download::SetFileSize(uint64 size)
{
	if(file_size_ || size == 0) 
		return;

	byte b = 0;
	if(file_->Write(&b, size - 1, 1) <= 0) 
	{
		status_ = ERROR;
		file_->Close();
		return;
	}
	file_size_ = size;
	
	file_map_->Init(file_size_);
}

bool Download::Create(const DownloadRequest& rq)
{
	if(!file_->Open(file_name_, AF_CREATE | AF_READ | AF_WRITE))
	{
		verb.bas << "Can't create partial file: " << file_name_ << verb.flush;
		status_ = ERROR;
		return false;
	}
	
	//std::cout << rq.size << std::endl;
	SetFileSize(rq.size);
	
	sha1_ = rq.sha1;
	ttr_ = rq.ttr;
	md5_ = rq.md5;
	ed2k_ = rq.ed2k;
	
	base_name_ = rq.base_name;
	
	for(size_t i = 0; i < rq.sources.size(); ++i)
		AddSource(rq.sources[i]);
	
	Save();
	return true;
}
	
void Download::OnFileContent(const byte* buf, uint64 offset, uint64 length, uint64 total)
{
	MLock lock(mx_file_);
	if(file_->Write(buf, offset, length) <= 0)
		status_ = ERROR;
}

void Download::OnTigerTree(const byte* buf, uint64 length)
{
	MLock lock(mx_data_);
	if(tiger_->Empty() && file_size_)
	{
		ByteVector v;
		v.reserve(length);
		std::copy(buf, buf + length, std::back_inserter(v));
		tiger_->FromBytes(v, file_size_);
		if(!tiger_->Empty())
			file_map_->SetVerificationSize(tiger_->MinimalRange());
	}
}

bool Download::NeedTigerTree()
{
	MLock lock(mx_data_);
	return tiger_->Empty();
}

void Download::Load()
{
	if(!file_->Open(file_name_, AF_READ | AF_WRITE))
	{
		verb.bas << "Can't open file: " << file_name_ << verb.flush;
		status_ = ERROR;
		return;
	}
	
	file_size_ = file_->Size();
	
	std::ifstream f(inf_name_.c_str());
	if(!f.good())
	{
		verb.bas << "Can't open file: " << inf_name_ << verb.flush;
		return;
	}
	
	while(f)
	{
		std::string line;
		getline(f, line);
		std::string::size_type sep = line.find(":");
		if(sep == std::string::npos)
			continue;
		std::string param = boost::trim_copy(line.substr(0, sep));
		std::string value = boost::trim_copy(line.substr(sep + 1));
		if(param == "sha1") sha1_.Decode(value);
		else if(param == "md5") md5_.Decode(value);
		else if(param == "ed2k") ed2k_.Decode(value);
		else if(param == "ttr") ttr_.Decode(value);
		else if(param == "paused") active_ = value != "true";
		else if(param == "name") names_.insert(value);
		else if(param == "source") AddSource(value);
		else if(param == "basename") base_name_ = value;
		else if(param == "map")
		{
			FileMap::PartList parts;
			std::stringstream s(value);
			FileMap::Part p;
			uint num;
			while(s >> p.first_byte >> p.last_byte >> num)
			{
				p.status = num;
				parts.insert(p);
			}
			file_map_->Set(parts);
		}
		else if(param == "tigertree") 
		{
			ByteVector raw;
			if(Base64ToBytes(value, raw) && file_size_)
				tiger_->FromBytes(raw, file_size_);
			if(!tiger_->Empty())
				file_map_->SetVerificationSize(tiger_->MinimalRange());
		}
	}
	f.close();
}

bool Download::Save()
{
	MLock lock(mx_data_);
	std::ofstream f(inf_name_.c_str());
	if(!f.good()) return false;
	if(!active_) f << "paused: true" << std::endl;
	if(!sha1_.Empty()) f << "sha1:" << sha1_.Encode() << std::endl;
	if(!md5_.Empty()) f << "md5:" << md5_.Encode() << std::endl;
	if(!ttr_.Empty()) f << "ttr:" << ttr_.Encode() << std::endl;
	if(!ed2k_.Empty()) f << "ed2k:" << ed2k_.Encode() << std::endl;
 
	if(!base_name_.empty())
		f << "basename:" << base_name_ << std::endl;
 
	for(Names::iterator i = names_.begin(); i != names_.end(); ++i)
		f << "name:" << *i << std::endl;

	for(std::map<address4, SourceHost>::iterator i = sources_.begin(); i != sources_.end(); i++)
	{
		f << "source:" << AddrToStr(i->first);
		if(!i->second.uri.empty())
			f << i->second.uri;
		f << std::endl;
	}
 
	ByteVector bytes;
	
	tiger_->ToBytes(bytes);
	f << "tigertree: " << BytesToBase64(bytes) << std::endl;
	
	FileMap::PartList parts = file_map_->Get();
	f << "map:";
	for(FileMap::PartList::iterator i = parts.begin(); i != parts.end(); ++i)
	{
		FilePartStatus st = i->status;
		if(st == FP_ACTIVE) st = FP_EMPTY;
		f << " " << i->first_byte << " " << i->last_byte << " " << uint(st);
	}
	f << std::endl;
	
	f.close();
 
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

void Download::ConnectSources()
{
	int count = 0;
	std::map<address4, SourceHost>::iterator i;
	MLock lock(mx_data_);
	for(i = sources_.begin(); i != sources_.end() && traf_manager.AllowDownload() && Downloader::Count() < settings.net.max_downloads && NeedSources() && count < 15;) 
	{
		//FIXME make nice multiple connections
		if(i->second.try_after < uint(time(0)) && i->second.downloads < 1 + 0*i->second.max_downloads)
		{
			i->second.downloads++;
			i->second.try_after = time(0) + 5 * 60;
			
			MLock lock_net(mx_net_);
			Downloader* p = new Downloader(this, i->first, i->second.uri.empty() ? default_uri_ : i->second.uri);
			p->Connect();
			downloaders_.push_back(p);
			
			++count;
			if(i->second.downloads >= i->second.max_downloads) ++i;
			
		}
		else ++i;
	}
	verb.dev << ToString(count) << " downloader(s) created" << verb.flush;
}

void Download::AddSource(const SourceHost& src)
{
	MLock lock(mx_data_);
	std::map<address4, SourceHost>::iterator i = sources_.find(src.address);
	if(i == sources_.end()) 
		sources_[src.address] = src;
	else {
		if(!src.hubs.empty()) sources_[src.address].hubs = src.hubs;
		if(src.guid) sources_[src.address].guid = src.guid;
	}
	
}

void Download::DetachDownloader(Downloader* p)
{
	if( p->CloseReason() == Downloader::NOFILE || sources_[p->Address()].failures >= MAX_FAILURES) 
		sources_.erase(p->Address());
	else {
		assert(sources_[p->Address()].downloads > 0);
		sources_[p->Address()].downloads--;
		sources_[p->Address()].try_after = time(0) + (p->retry_after_ ? p->retry_after_ : 180);
		if(p->retry_after_) verb.adv << AddrToStr(p->Address()) << " will retry download in " << p->retry_after_ << verb.flush;
	}
}

bool Download::Active()
{
	return active_;
}

void Download::UpdateDownloaders() 
{
	std::vector<Downloader*>::iterator i;

	for(i = downloaders_.begin(); i != downloaders_.end(); i++) 
		(*i)->Tic();

	for(i = downloaders_.begin(); i != downloaders_.end();) 
	{
//		for(std::vector<Downloader*>::iterator j = downloaders_.begin(); j != downloaders_.end(); ++j)
//			if(i != j && (*i)->status_== Downloader::TRANSFER && (*j)->status_ == Downloader::TRANSFER && (*i)->task_==Downloader::FILE && (*j)->task_==Downloader::FILE)
//				assert((*i)->offset_ + (*i)->length_ - 1 < (*j)->offset_ || (*i)->offset_ > (*j)->offset_ + (*j)->length_ - 1);
		if((*i)->IsClosed()) 
		{
			if( (*i)->CloseReason() == Downloader::CONNECT_TIMEOUT ) 
			{
				//let's push it
				assert(sources_.find((*i)->Address()) != sources_.end());
				SourceHost& src = sources_[(*i)->Address()];
				src.failures++;
				if(!src.hubs.empty() && src.failures < MAX_FAILURES) {
					verb.adv << "Failed to connect to " << AddrToStr(src.address) <<
							" to download file. Pushing." << verb.flush;
					download_manager.RequestPush(src.guid, *src.hubs.begin());
				}
			}
			else 
			{
				sources_[(*i)->Address()].failures = 0;
			}
			
			verb.dev << "TIC: Deleting downloader " << IpToStr((*i)->GetHostIp()) << verb.flush;
			
			mx_data_.Lock();
			DetachDownloader(*i);
			mx_data_.Unlock();
			
			delete *i;
			//KillDownloader(*i);
			i = downloaders_.erase(i);
		}
		else if((*i)->queued_ && !NeedSources()) 
		{
			mx_data_.Lock();
			DetachDownloader(*i);
			mx_data_.Unlock();
			delete *i;
			i = downloaders_.erase(i);
		}
		else i++;
	}
		
	/*
	//Distribute tasks
	for(i = downloaders.begin(); i != downloaders.end(); i++) {
		if( (*i)->Status() != Downloader::IDLE ) continue; //Only for idle downloaders
		
		Downloader& dl = **i;
		
		bool task = false; //No task
		
		dl.sha1 = info_.sha1;
		dl.ttr = info_.ttr;
	
		if(p_file->NeedTigerTree() && dl.HasTiger()) {
			dl.task = Downloader::TIGER;
			task = true; //Valid task (getting tiger)
		} else if( NeedDownloaders() ) {
			if(dl.file_uri.empty()) {
				mx_data.Lock();
				dl.file_uri = sources_[dl.Address()].uri;
				mx_data.Unlock();
				if(dl.file_uri.empty()) {
					if(!info_.sha1.Empty()) dl.file_uri = "/uri-res/N2R?urn:sha1:" + info_.sha1.Encode();
					else if(!info_.ttr.Empty()) dl.file_uri = "/uri-res/N2R?urn:ttr:" + info_.ttr.Encode();
					else if(!info_.md5.Empty()) dl.file_uri = "/uri-res/N2R?urn:md5:" + info_.md5.Encode();
					else if(!info_.ed2k.Empty()) dl.file_uri = "/uri-res/N2R?urn:ed2k:" + info_.ed2k.Encode();
				}
			}
				
			dl.task = Downloader::FILE;
				
			task = p_file->RequestEmptyFragment(dl.fragment);
		}
	
		if(task) dl.BeginRequest();
		else dl.Close();	
	}
	*/	
}

void Download::Tic()
{
	mx_data_.Lock();
	if(!active_ || status_ == DONE || status_ == ERROR || status_ == CANCELED)
	{
		mx_data_.Unlock();
		return;
	}
	mx_data_.Unlock();
	
	switch ( status_ ) 
	{
		case TRANSFER: 
		{
			FilePartStatus st = file_map_->Status();
			if( st & (FP_EMPTY | FP_ACTIVE | FP_INVALID) ) 
			{
				DoSearchRoutines();
					
				if( Since(time_sources_) > PERIOD_SOURCES ) 
				{
					time_sources_ = time(0);
					ConnectSources();
				}
					
				if(Since(time_save_) > PERIOD_SAVE) 
				{
					time_save_ = time(0);
					Save();
				}
					
				UpdateDownloaders();
			}
			
			/*mx_data_.Lock();
			if(st & FP_FULL && st != FP_FULL && !tiger_->Empty())
				dlthread.RequestTigerTreeValidation(this);
			mx_data_.Unlock();
		*/
			if(thread_jobs_ == 0 && file_map_->Status() & FP_VALIDATABLE)
				dlthread.RequestTigerTreeValidation(this);

			if(thread_jobs_ == 0 && (st == FP_FULL || st == FP_VALID))
			{
				TerminateAllDownloaders();
				if(st == FP_FULL)
				{
					status_ = HASH;
					dlthread.RequestHashValidation(this, sha1_, ttr_, md5_, ed2k_);
				}
				else if(st == FP_VALID)
				{
					integrity_ = VALID;
					status_ = MOVE;
					DoFileMove();
				}
			}

		}
		break;
		
		case MOVE: {
			if(thread_jobs_ == 0) 
			{
				unlink(inf_name_.c_str());
				status_ = DONE;
			}
		}
		break;
		
		case HASH:
			if(thread_jobs_ == 0) {
				status_ = MOVE;
				DoFileMove();
			}
			break;
		
		case ERROR: break;
		case DONE: break;
		case CANCELED: break;
	}
	
}

void Download::DoFileMove()
{
	std::string move_name = GetName();
	if(integrity_ != VALID) move_name.insert(0, "CORRUPTED_");
	dlthread.RequestMove(this, settings.general.complete_folder + "/" + move_name);
}

bool Download::HandleGIV(const GUID& guid, AsyncSocket* p_askt)
{
	if( NeedSources() ) return false;
	
	MLock lock(mx_data_);
	
	std::map<address4, SourceHost>::iterator i = sources_.begin();
	
	while(i != sources_.end() && i->second.guid != guid) i++;
	
	if(i != sources_.end()) {
		if(i->second.downloads < i->second.max_downloads && 
		  traf_manager.AllowDownload() && 
		  Downloader::Count() < settings.net.max_downloads &&
		  NeedSources()) 
		{
			verb.adv << "Connected to " << AddrToStr(i->first) << " indirectly. IP: " <<
					IpToStr(p_askt->GetHostIp()) << verb.flush;
			i->second.downloads++;
			Downloader* p = new Downloader(this, i->first, i->second.uri.empty() ? default_uri_ : i->second.uri);
			p->Assign(p_askt);
			MLock lock_net(mx_net_);
			downloaders_.push_back(p);
			lock.Unlock();
		}
		return true; //Handled anyway
	}
	else {
		return false;
	}
	
	
}


Download::StatusType Download::Status()
{
	return status_;
}

bool Download::Cancel()
{
	if(status_ == MOVE || status_ == HASH) 
		return false;
	active_ = false;
	dlthread.Cancel(this);
	MLock lock(mx_net_);
	TerminateAllDownloaders();
	file_->Close();
	
	//std::cout << "removing: " << base_name_ << std::endl;
	unlink(file_name_.c_str());
	unlink(inf_name_.c_str());
	
	status_ = CANCELED;
	
	return true;
}

void Download::DoSearchRoutines()
{
	const time_t max_search_time = 60; //1 min
	const time_t search_period = 5 * 50; //5 mins
	mx_data_.Lock();
	Search::Ptr p = search_;
	mx_data_.Unlock();
	
	if(p)
	{
		srch::Result result;
		while(p->Pop(result))
		{
			AddSource(result.sender_address, result.sender_guid, result.hubs);
	
			if(!result.hit.dn.empty()) AddName(result.hit.dn);
			if(sha1_.Empty()) sha1_ = result.hit.sha1;
			if(ttr_.Empty()) ttr_ = result.hit.ttr;
			if(md5_.Empty()) md5_ = result.hit.md5;
			if(ed2k_.Empty()) ed2k_ = result.hit.ed2k;
	
			if(file_size_ == 0 && result.hit.size) 
				SetFileSize(result.hit.size);
		}

	}
	
	mx_data_.Lock();
	if(search_ && Since(search_timestamp_) > max_search_time)
		StopSearch();
	if(!search_ && Since(search_timestamp_) > search_period)
	{
		srch::Criteria descr;
		descr.sha1 = sha1_;
		descr.ttr = ttr_;
		descr.md5 = md5_;
		descr.ed2k = ed2k_;
		search_ = search_manager.Create(descr, Search::DOWNLOAD);
		search_timestamp_ = time(0);
	} 
	mx_data_.Unlock();
}

bool Download::NeedSources()
{
	return file_map_->Status() & FP_EMPTY;
}

void Download::StopSearch()
{
	if(search_)
	{
		search_timestamp_ = time(0);
		search_manager.Remove(search_->GetID());
		search_.reset();
	}
}

void Download::GetInfo(DownloadInfo& info)
{
	MLock lock1(mx_net_);
	MLock lock2(mx_data_);
	
	info.file_name = GetName();
	info.file_size = file_size_;
	info.paused = !active_;
	info.status = status_;
	info.total_sources = sources_.size();
	info.tiger = !tiger_->Empty();
	info.sha1 = sha1_;
	info.ttr = ttr_;
	info.md5 = md5_;
	info.ed2k = ed2k_;
	info.valid_min = tiger_->MinimalRange();
	info.file_map = file_map_;
	std::copy(names_.begin(), names_.end(), std::back_inserter(info.names));
	info.avr_in = 0;
	for(std::vector <Downloader*>::iterator i = downloaders_.begin(); i != downloaders_.end(); ++i)
	{
		info.avr_in += (*i)->GetAvrIn();
		info.downloaders.push_back((*i)->Info());
	}
}

std::string Download::GetName()
{
	if(!base_name_.empty()) return base_name_;
	return names_.empty() ? RelativeName(file_name_) : *names_.begin();
}

void Download::Resume()
{
	active_ = true;
}
	
FileMap::Ptr Download::GetFileMap()
{
	return file_map_;
}

void Download::Stop() 
{
	if(status_ == TRANSFER && active_)
	{
		mx_data_.Lock();
		active_ = false;
		mx_data_.Unlock();
		mx_net_.Lock();
		TerminateAllDownloaders();
		mx_net_.Unlock();
		StopSearch();
	}
}

void Download::TerminateAllDownloaders()
{
	std::vector<Downloader*>::iterator i;
	for(i = downloaders_.begin(); i != downloaders_.end(); i++) 
	{
		mx_data_.Lock();
		sources_[(*i)->Address()].downloads--;
		mx_data_.Unlock();
		
		(*i)->Close();
		delete *i;
	}
	downloaders_.clear();
}

void Download::AddName(const std::string& str)
{
	if(!str.empty() && ValidFileName(str))
	{
		MLock lock(mx_data_);
		names_.insert(str);
		if(base_name_.empty())
			base_name_ = str;
	}
}

/*void Download::GetSources(std::vector<address4>& vec)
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
	for(i = info_.known_names.begin(); i != info_.known_names.end(); i++)
		vec.push_back(*i);
	
}

uint Download::GetID()
{
	return id;
}
*/

