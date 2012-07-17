/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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

#include <set>
#include <algorithm>
#include <assert.h>
#include <stdexcept>

#include "../app.hpp"
#include "manager.hpp"
#include "../settings.hpp"
#include "../filesystem.hpp"
#include "../share.hpp"
#include "../filemap.hpp"
#include "download.hpp"
#include "foreach.hpp"
#include "../trafmanager.hpp"
#include "recipe.hpp"
#include "../verb.hpp"

namespace dl {

using FileSystem::ScanDirectory;
using FileSystem::IsRegularFile;

namespace {

inline int GetWeight(DownloadPtr p)
{
	using namespace dl_state;

	enum {LOW = 0, AVERAGE = 500, HIGH = 1000};

	int w = 0;
	switch(p->state())
	{
		case HASH:
		case MOVE:
		case ERROR:
			w = HIGH;
			break;
		case STOP:
		case TRANSFER:
			w = AVERAGE + p->priority();
			break;
		case PAUSE:
			w = LOW;
			break;
	}

	return w;
}

bool CompareDownloads(DownloadPtr p1, DownloadPtr p2)
{
	return GetWeight(p1) > GetWeight(p2);
	/*
	const Download::StatusType s1 = p1->Status();
	const Download::StatusType s2 = p2->Status();
	
	enum Weigth {HIGH, MIDDLE, LOW};
	int w1
	if(s1 == Download::HASH || s1 == Download::MOVE || s1 == Download::ERROR) return true;
	if(s1 == Download::STOP || s1 == Download::PAUSE) return false;
	if(s2 == Download::HASH || s2 == Download::MOVE || s2 == Download::ERROR) return false;
	

	if(s1 == s1 == Download::ERROR || s1 == Download::MOVE || s1 == Download::HASH)
		return true;

	if(s1 == Download::TRANSFER && (s2 == Download::TRANSFER || s2 == Download::STOP) && p1->Priority() >= p2->Priority())
		return true;

	if((s1 == Download::TRANSFER || s1 == Download::STOP) && (s2 == Download::TRANSFER || s2 == Download::STOP))
		return p1->Priority() > p2->Priority();

	return false;
	*/
}

} //namespace 

Manager::Manager()
{
}

void Manager::Detach(DownloadPtr p)
{
	for(uint i = 0; i < downloads_.size(); ++i)
		if(downloads_[i] == p)
		{
			downloads_.erase(downloads_.begin() + i);
			break;
		}
	update_queue();
}

void Manager::onGiv(TcpSocketPtr pSock, ip::Endpoint endpoint, const std::string& message)
{
	const std::string::size_type sep = message.find(":");
	if(sep == std::string::npos) throw std::range_error("GIV separator not found");

	const std::string hex = message.substr(sep + 1, 32);
	if(hex.size() != 32) throw std::runtime_error("Bad hex code in GIV request");

	Guid guid;
	conv::Hex::decode(hex.begin(), hex.end(), guid.begin());

	for(DownloadsContainer::iterator i = downloads_.begin(); i != downloads_.end(); ++i)
	{
		if((*i)->hasSource(guid))
		{
			(*i)->onGiv(pSock, endpoint); 
			return;
		}
	}
}

void Manager::OnTimer( std::time_t now )
{
	DownloadsContainer::iterator i = downloads_.begin();
//	while(i != downloads_.end() && (*i)->Status() == Download::TRANSFER && app::GetTraffIn()->Amount())
	while(i != downloads_.end() && (*i)->state() == dl_state::TRANSFER)
	{
		(*i)->OnTimer( now );
		++i;
	}
}

inf::Manager Manager::info() const
{
	inf::Manager i;
	foreach(DownloadPtr p, downloads_)
		i.downloads.push_back(p->id());
	return i;
}

Id Manager::create(const Recipe& req)
{
	for(DownloadsContainer::iterator i = downloads_.begin(); i != downloads_.end(); ++i)
	{
		share::WeakInfo inf = (*i)->GetFileInfo();
		if(
			(!req.sha1.empty() && req.sha1 == inf->sha1) ||
			(!req.ttr.empty() && req.ttr == inf->ttr) ||
			(!req.md5.empty() && req.md5 == inf->md5) ||
			(!req.ed2k.empty() && req.ed2k == inf->ed2k) 
		  )
		{
			throw std::runtime_error("Alredy downloaded");
		}
	}

	if(req.sha1.empty() && req.ttr.empty() && req.md5.empty() && req.ed2k.empty())
		assert(!"Can't be so");

	std::string name;
	if(!req.sha1.empty()) name = "sha1_" + req.sha1.toString();
	else if(!req.ttr.empty()) name = "ttr_" + req.ttr.toString();
	else if(!req.md5.empty()) name = "md5_" + req.md5.toString();
	else if(!req.ed2k.empty()) name = "ed2k_" + req.ed2k.toString();
	else throw std::runtime_error("No hash");

	share::FileInfo info;
	info.partial = idgen_.get();
	info.name = req.name.empty() ? name : req.name;
	info.path = app::settings()->general.incomplete + "/" + name;
	info.size = req.size;
	info.sha1 = req.sha1;
	info.ttr = req.ttr;
	info.md5 = req.md5;
	info.ed2k = req.ed2k;

	std::fstream file;
	file.open(info.path.c_str(), std::ios::binary | std::ios::out | std::ios::trunc);
	if(!file.good())
		throw std::runtime_error("Can't create file " + info.path);
	file.close();

	share::WeakInfo wi = share::inst().add(info);
	if(!wi) throw std::runtime_error("Can't create file info" + info.path);

	DownloadPtr pDownload(new Download(*this, info.partial));
	pDownload->Open(info.path);
	downloads_.push_back(pDownload);
	foreach(const SourceHost& h, req.sources)
		pDownload->add_source(h);
	pDownload->SaveParams();
	update_queue();

	return info.partial;
}

DownloadPtr Manager::get(Id id) const 
{
	DownloadPtr p;
	foreach(DownloadPtr p, downloads_)
		if(p->GetFileInfo()->partial == id) return p;

	throw std::runtime_error("Bad Id");
}

void Manager::resume(Id id)
{
	get(id)->resume();
	update_queue();
}

inf::Download Manager::info_download(Id id) const
{
	return get(id)->info();
}

void Manager::cancel(Id id)
{
	DownloadPtr p(get(id));
	p->cancel();
	Detach(p);

	update_queue();
}

void Manager::pause(Id id)
{
	get(id)->pause();
	update_queue();
}

void Manager::set_priority(Id id, uint n)
{
	get(id)->priority(n);
	update_queue();
}

void Manager::Start()
{
	verb1::dl << "Loading downloads" << std::endl;
	typedef std::vector<std::string> FileNames;
	FileNames files;
	ScanDirectory(app::settings()->general.incomplete, std::back_inserter(files), FileSystem::REGULAR_FILE, FileSystem::NOT_FOLLOW);

	for(FileNames::iterator i = files.begin(); i != files.end(); ++i) 
	{
		Id id = idgen_.get();
		DownloadPtr pDownload(new Download(*this, id));
		try { pDownload->Open(*i); }
		catch (std::runtime_error& e)
		{
			verb1::dl << "Can't create download for file: " << *i << " Error: " << e.what() << std::endl;
			continue;
		}
		share::FileInfo f = *pDownload->GetFileInfo();
		f.partial = id;
		share::inst().update(f);
		downloads_.push_back(pDownload);
	}	

	update_queue();

	verb1::dl << downloads_.size() << " download(s) created." << std::endl;
}

void Manager::update_queue()
{
	using namespace dl_state;

	std::stable_sort(downloads_.begin(), downloads_.end(), CompareDownloads);
	uint active = app::settings()->net.maxFiles;

	std::size_t i = 0;
	for(i = 0; i < downloads_.size() && active; ++i)
	{
		DownloadPtr p = downloads_[i];
		if(p->state() == STOP)
			p->resume();
		if(p->state() == TRANSFER)
			--active;
	}

	for(; i < downloads_.size(); ++i)
	{
		DownloadPtr p = downloads_[i];
		if(p->state() == TRANSFER)
			p->Stop();
	}
}

void Manager::Shutdown()
{
	foreach(DownloadPtr p, downloads_) p->Stop();
	downloads_.clear();
}

} // namespace dl

