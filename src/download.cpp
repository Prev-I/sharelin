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
#include "dlsources.h"
#include "debug.h"

extern Settings settings;
extern TrafManager traf_manager;
extern SearchManager search_manager;
extern ShareManager share_manager;
extern DownloadManager download_manager;

const time_t SEARCH_DURATION = 3 * 60;
const time_t SEARCH_INTERVAL = 3 * 60;
const time_t PERIOD_SOURCES = 10;
const time_t PERIOD_SAVE = 30;

static DLThread dlthread;

Download::Download(const std::string& name)
{
	file_name_ = settings.general.incomplete_folder + "/" + name;
	inf_name_ = settings.general.incomplete_folder + "/inf/" + name + ".inf";
	std::string uri = name;
	boost::replace_first(uri, "_", ":");
	default_uri_ = "/uri-res/N2R?urn:" + uri;
	search_timestamp_ = 0;
	thread_jobs_ = 0;
	file_size_ = 0;
	priority_ = 0;
	file_.reset(new AsyncFile);
	status_ = STOPPED;
	file_map_ = FileMap::Ptr(new FileMap);
	tiger_.reset(new TigerTree);
	pSources_ = new DownloadSources;
	periodSources_.SetSeconds(10, Period::RAND_WAIT);
	periodSave_.SetMinutes(2, Period::RAND_WAIT);

}

Download::~Download()
{
	assert(downloaders_.empty());
	StopSearch();
	delete pSources_;
}

void Download::SetHostMaxDownloaders(const address4& addr, uint max)
{
	pSources_->SetMaxConnections(addr, max);
}

void Download::SetFileSize(uint64 size)
{
	if(file_size_ || size == 0) 
		return;

	byte b = 0;
	if(file_->Write(&b, size - 1, 1) <= 0) 
	{
		verb.fix << "Can't set file size: " << file_name_ << verb.flush;
		status_ = ERROR;
		file_->Close();
		return;
	}
	file_size_ = size;
	
	file_map_->Init(file_size_);
}

bool Download::Create(const DownloadRequest& rq)
{
	int fd = open(file_name_.c_str(), O_CREAT | O_RDWR);
	if(fd < 0) 
	{
		status_ = ERROR;
		verb.bas << "Can't create partial file: " << file_name_ << verb.flush;
		return false;
	}

	if(rq.size > 0)
	{
		file_size_ = rq.size;
		char c = 0;
		if(fchmod(fd, S_IRUSR | S_IWUSR) == -1 || pwrite(fd, &c, 1, rq.size - 1) < 1)
		{
			close(fd);
			status_ = ERROR;
			verb.bas << "Can't initialize partial file: " << file_name_ << verb.flush;
			return false;
		}
		file_map_->Init(file_size_);
	}
	close(fd);

	/*if(!file_->Open(file_name_, AF_CREATE | AF_READ | AF_WRITE))
	{
		status_ = ERROR;
		return false;
	}
	
	SetFileSize(rq.size);
*/	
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
	{
		verb.fix << "Can't write file: " << file_name_ << verb.flush;
		status_ = ERROR;
	}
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
/*	
	if(!file_->Open(file_name_, AF_READ | AF_WRITE))
	{
		verb.bas << "Can't open file: " << file_name_ << verb.flush;
		status_ = ERROR;
		return;
	}
	
	file_size_ = file_->Size();
*/	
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
		else if(param == "paused") status_ = value != "true" ? STOPPED : PAUSED;
		else if(param == "priority") priority_ = atoi(value.c_str());
		else if(param == "size") file_size_ = atoll(value.c_str());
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
	f << "priority:" << int(priority_) << std::endl;
	f << "size:" << file_size_ << std::endl;
	if(status_ == PAUSED) f << "paused: true" << std::endl;
	if(!sha1_.Empty()) f << "sha1:" << sha1_.Encode() << std::endl;
	if(!md5_.Empty()) f << "md5:" << md5_.Encode() << std::endl;
	if(!ttr_.Empty()) f << "ttr:" << ttr_.Encode() << std::endl;
	if(!ed2k_.Empty()) f << "ed2k:" << ed2k_.Encode() << std::endl;
 
	if(!base_name_.empty())
		f << "basename:" << base_name_ << std::endl;
 
	for(Names::iterator i = names_.begin(); i != names_.end(); ++i)
		f << "name:" << *i << std::endl;

	std::vector <SourceHost> sources;
	pSources_->Dump(std::back_inserter(sources));
	for(size_t i = 0; i < sources.size(); ++i)
	{
		const SourceHost& host = sources[i];
		if(host.hubs.empty())
		{
			f << "source:" << AddrToStr(host.address);
			if(!host.uri.empty())
				f << "/" << host.uri;
			f << std::endl;
		}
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
	pSources_->Add(sh);
}

void Download::ConnectSources()
{
	uint numConnects = 10;
	SourceHost host;
	while(numConnects-- && traf_manager.AllowDownload() && Downloader::Count() < settings.net.max_downloads && pSources_->Suggest(host))
	{
		Downloader* p = new Downloader(this, host.address, host.uri.empty() ? default_uri_ : host.uri);
		p->Connect();
		MLock lock(mx_net_);
		downloaders_.push_back(p);
	}
}

void Download::UpdateDownloaders() 
{
	mx_net_.Lock();
	Downloaders tmpDownloaders = downloaders_;
	mx_net_.Unlock();
	Downloaders::iterator i;
	for(i = tmpDownloaders.begin(); i != tmpDownloaders.end(); ++i) 
		(*i)->Tic();

	MLock lock(mx_net_);
	for(i = downloaders_.begin(); i != downloaders_.end();) 
	{
		const address4 address = (*i)->Address();
		if((*i)->IsClosed()) 
		{
			DownloadSources::HostStatus status;
			switch((*i)->CloseReason())
			{
				case Downloader::NOFILE:
					status = DownloadSources::BADHOST;
					break;
				default:
					status = DownloadSources::WAIT;
			}
			pSources_->OnDisconnected(address, status);

			SourceHost host = pSources_->GetHost(address);
			if((*i)->CloseReason() == Downloader::CONNECT_TIMEOUT && !host.address.Empty() && !host.hubs.empty())
			{
				verb.adv << "Failed to connect to " << AddrToStr(host.address) <<
						" to download file. Pushing." << verb.flush;
				download_manager.RequestPush(host.guid, host.hubs[rand() % host.hubs.size()]);
			}
			
			delete *i;
			i = downloaders_.erase(i);
		}
		else if((*i)->queued_ && !NeedSources()) 
		{
			pSources_->OnDisconnected(address, DownloadSources::GOOD);
			delete *i;
			i = downloaders_.erase(i);
		}
		else ++i;
	}
}

void Download::Tic()
{
	MLock lockExtnet(mxExtnet_);

	switch (status_) 
	{
		case TRANSFER: 
		{
			if(!file_map_->Complete())
			{
				DoSearchRoutines();
					
				if(periodSources_.Set() && NeedSources())
					ConnectSources();

				if(periodSave_.Set())
					Save();

				UpdateDownloaders();
			}
			
			if(thread_jobs_ == 0 && file_map_->Validatable())
				dlthread.RequestTigerTreeValidation(this);

			if(thread_jobs_ == 0 && file_map_->Complete())
			{
				TerminateAllDownloaders();
				FilePartStatus st = file_map_->Status();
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
		
		case MOVE: 
		{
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
		case STOPPED: break;
		case PAUSED: break;
		case QUEUED: break;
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
	const SourceHost host = pSources_->GetHost(guid);
	if(!host.address.Empty())
	{
		MLock lock(mx_net_);
		if(traf_manager.AllowDownload() && Downloader::Count() < settings.net.max_downloads && NeedSources())
		{
			verb.adv << "Connected to " << AddrToStr(host.address) << " indirectly. IP: " <<
					IpToStr(p_askt->GetHostIp()) << verb.flush;
			pSources_->AddConnection(host.address);
			Downloader* p = new Downloader(this, host.address, host.uri.empty() ? default_uri_ : host.uri);
			p->Assign(p_askt);
			downloaders_.push_back(p);
		}
		return true;
	}
	return false;
}


Download::StatusType Download::Status()
{
	return status_;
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
			pSources_->Add(SourceHost(result.sender_address, result.sender_guid, result.hubs));
	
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
	return file_map_->NeedSources();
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
	info.status = status_;
	info.total_sources = pSources_->Size();
	info.tiger = !tiger_->Empty();
	info.sha1 = sha1_;
	info.priority = priority_;
	info.ttr = ttr_;
	info.md5 = md5_;
	info.ed2k = ed2k_;
	info.valid_min = tiger_->MinimalRange();
	info.file_map = file_map_;
	std::copy(names_.begin(), names_.end(), std::back_inserter(info.names));
	info.avr_in = 0;
	for(Downloaders::iterator i = downloaders_.begin(); i != downloaders_.end(); ++i)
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

bool Download::Resume()
{
	MLock lock(mx_data_);
	if(status_ == PAUSED || status_ == STOPPED || status_ == QUEUED)
	{
		if(!file_->Open(file_name_, AF_READ | AF_WRITE))
		{
			verb.fix << "Can't resume download: can't open file: " << file_name_ << verb.flush;
			status_ = ERROR;
			return false;
		}
	
		file_size_ = file_->Size();
		status_ = TRANSFER;
		return true;
	}
	return false;
}
	
FileMap::Ptr Download::GetFileMap()
{
	return file_map_;
}

bool Download::Stop() 
{
	if(status_ == TRANSFER || status_ == ERROR)
	{
		MLock lock(mxExtnet_);
		TerminateAllDownloaders();
		StopSearch();
		dlthread.Cancel(this);
		file_->Close();
		return true;
	}

	return status_ == QUEUED || status_ == STOPPED || status_ == PAUSED;
}

void Download::SetPaused()
{
	MLock lock(mx_data_);
	if(Stop() && status_ != STOPPED)
	{
		status_ = PAUSED;
		lock.Unlock();
		Save();
	}
}

void Download::SetQueued()
{
	MLock lock(mx_data_);
	if(Stop() && status_ != PAUSED)
		status_ = QUEUED;
}

void Download::SetStopped()
{
	MLock lock(mx_data_);
	if(Stop())
		status_ = STOPPED;
}

bool Download::SetCanceled()
{
	MLock lock(mx_data_);
	if(Stop())
	{
		file_->Close();
		unlink(file_name_.c_str());
		unlink(inf_name_.c_str());
		status_ = CANCELED;
	
		return true;
	}
	return false;
}

void Download::TerminateAllDownloaders()
{
	for(Downloaders::iterator i = downloaders_.begin(); i != downloaders_.end(); ++i) 
	{ 
		pSources_->OnDisconnected((*i)->Address(), DownloadSources::GOOD);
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

void Download::SetPriority(byte priority)
{
	priority_ = priority;
}

byte Download::Priority()
{
	return priority_;
}
