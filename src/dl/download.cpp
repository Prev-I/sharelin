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

#include <vector>
#include <stdexcept>
#include <sstream>
#include <fstream>

#include <boost/algorithm/string.hpp>

#include "download.hpp"
#include "../filesystem.hpp"
#include "hashes.hpp"
#include "../share.hpp"
#include "../settings.hpp"
#include "conv/conv.hpp"
#include "../asynctaskserver.hpp"
#include "foreach.hpp"
#include "../filemanager.hpp"
#include "../search.hpp"
#include "../filemap.hpp"
#include "../asynchash.hpp"
#include "manager.hpp"
#include "../app.hpp"
#include "../trafmanager.hpp"
#include "../g2net.hpp"
#include "../history.hpp"
#include "../verb.hpp"
#include "util.hpp"
#include "downloader.hpp"

namespace dl {

using FileSystem::FileName;
using FileSystem::FileSize;
using FileSystem::MakeAvailableName;
using FileSystem::Unlink;

using boost::starts_with;
using boost::iequals;

using util::now;
using util::since;

uint Download::momentDlrs_ = 0;
std::time_t Download::moment_ = 0;

namespace {

const uint DOWNLOADERS_PER_SECOND = 5;
const std::time_t SOURCE_REST_TIME = 15 * 60;

} //namespace


Download::Download(Manager& m, Id id):
	manager_(m),
	id_(id),
	pFileMap_(new FileMap),
	status_(STOP),
	priority_(NORMAL),
	periodSources_(boost::posix_time::seconds(5)),
	periodSave_(boost::posix_time::minutes(5)),
	work_(app::GetTaskServer()),
	range_destribute_(downloaders_),
	traf_(*app::GetTraffIn())
{
}

void Download::Open(const std::string& path)
{
	const std::string fileName = FileName(path);

	Hashes::SHA1 sha1;
	Hashes::TTR ttr;
	Hashes::MD5 md5;
	Hashes::ED2K ed2k;

	try
	{
		if(starts_with(fileName, "sha1_"))
			sha1.fromString(fileName.substr(5));
		else if(starts_with(fileName, "ttr_"))
			ttr.fromString(fileName.substr(4));
		else if(starts_with(fileName, "md5_"))
			md5.fromString(fileName.substr(4));
		else if(starts_with(fileName, "ed2k_"))
			ed2k.fromString(fileName.substr(5));
		else throw std::runtime_error("temp file name");
	}
	catch (HashConversionError&)
	{
		throw std::runtime_error("temp file name conversion");
	}

	assert( !(sha1.empty() && ttr.empty() && md5.empty() && ed2k.empty()) );

	const file_offset_t fileSize = FileSize(path);

	fileInfo_ = share::inst().findPath(path);
	if (!fileInfo_)
	{
		verb1::dl << "No shared info for " << path << " creating" << std::endl;
		share::FileInfo info;
		info.name = FileName(path);
		info.path = path;
		info.size = fileSize;
		info.sha1 = sha1;
		info.ttr = ttr;
		info.md5 = md5;
		info.ed2k = ed2k;
		fileInfo_ = share::inst().add(info); 
		assert(fileInfo_);
	}
	
	OnFileSize(fileInfo_->size);

	LoadParams();
}

void Download::Pause()
{
	Stop();
	status_ = PAUSE;
}

void Download::Priority(unsigned n)
{
	if(n > HIGH) throw std::logic_error("Priority is too high");
	priority_ = n;
}

void Download::Cancel()
{
	Stop();
	Unlink(InfPath());
	Unlink(fileInfo_->path);
	share::inst().remove(fileInfo_);
	DetachMe();
}

bool Download::is_connected(ip::Endpoint e) const
{
	for(Downloaders::iterator i = downloaders_.begin(); i != downloaders_.end(); ++ i)
		if((*i)->endpoint() == e)
			return true;
	return false;
}
void Download::Push(ip::Endpoint ep)
{
	Sources::iterator i = sources_.find(ep);
	if(i == sources_.end()) return;
	SourceHostEx::Ptr pHost(i->second);
	if(app::firewalled()) return;
	if(pHost->guid.trivial()) return;
	if(pHost->hubs.empty()) return;

	const ip::Endpoint hub = pHost->hubs[rand() % pHost->hubs.size()];

	verb2::dl << "Pushing via " << hub << std::endl;
	ip::Endpoint self = app::endpoint();
	g2::Packet push;
	g2::Writer w(push);

	w.Begin(g2::PUSH);

	w.Begin(g2::TO);
	w.Write(pHost->guid.begin(), 16);
	w.Close(g2::TO);

	w.Pod(self.address.value);
	w.Pod(self.port);

	w.Close(g2::PUSH);

	/*push.payload.write_pod(self.address.value);
	push.payload.write_pod(self.port);
	g2::PacketIterator i = push.packets.add(G2::PacketType::TO);
	i->payload.write(guid.Get(), guid.Get() + 16);
	*/
	app::g2net()->sendUdp(hub, push);
}

bool Download::hasSource(Guid guid)
{
	for(Sources::iterator i = sources_.begin(); i != sources_.end(); ++i)
	{
		SourceHostEx::Ptr p = i->second;
		if(p->guid == guid)
			return true;
	}

	return false;
}

void Download::on_file(const bs::error_code& err, FileBufferPtr buf, Downloader::Ptr p)
{
	verb2::dl << "Downloader " << p->endpoint() << " has finished file fetching task: " << err.message() << std::endl;

	if(!err)
	{
		pFileMap_->set_full(buf->range());
		FileUpdated();
		assign_task(p);
	}
	else
		handle_error(err, p);
}

void Download::handle_error(const bs::error_code& err, Downloader::Ptr p)
{
	if(err != ba::error::operation_aborted)
		p->close();

	downloaders_.erase(p);
}

void Download::onGiv(TcpSocketPtr pSock, ip::Endpoint endpoint)
{
	for(Sources::iterator i = sources_.begin(); i != sources_.end(); ++i)
	{
		SourceHostEx::Ptr p = i->second;
		if(p->endpoint == endpoint)
		{
			if(AllowDownloader())
			{
				Downloader::Ptr pDownloader(new Downloader(*this, pSock, p->endpoint));
				downloaders_.insert(pDownloader);
				assign_task(pDownloader);
				++momentDlrs_;
			}
		}
	}
	/*
	if(sources_.find(guid) != sources_.end())
	{
		SourceHostEx::Ptr pHost = sources_[guid];
		if(AllowDownloader() && pHost->connections <= pHost->maxConnections)
		{
			Downloader::Ptr p(new Downloader(*this, pGatekeeper->GetSocketPtr(), pHost));
			downloaders_.insert(p);
			OnIdle(p);
		}
		return true;
	}
	*/
}

void Download::OnFileSize(file_offset_t size)
{
	if(pFileMap_->empty())
	{
		try 
		{ 
			char empty = 0;
			fio::AsyncFile file;
			file.open(fileInfo_->path, fio::RW); 
			file.write(&empty, 1, size - 1);
		}
		catch(std::exception&)
		{
			verb1::dl << "Can't resize file: " << fileInfo_->path << " to " << size << " bytes" << std::endl;
			status_ = ERROR;
			return;
		}
		pFileMap_->init(size);
		range_destribute_.set_map(pFileMap_);
	}
}

bool Download::AllowDownloader() const
{
	return 
		status_ == TRANSFER && 
		momentDlrs_ < DOWNLOADERS_PER_SECOND &&
		Downloader::instances() < app::settings()->net.maxDownloads&&
		!traf_.throttle() && 
		(pFileMap_->status().value() & (Integrity::EMPTY | Integrity::INVALID));
}

void Download::ConnectSource()
{
	SourceHostEx::Ptr pSource;
	for(Sources::iterator i = sources_.begin(); i != sources_.end(); ++i)
	{
		SourceHostEx::Ptr p = i->second;
		if(app::now() < p->connectAfter) continue;
		if(is_connected(p->endpoint)) continue;

		pSource = p;
		break;
	}

	if(!pSource) return;

	verb2::dl << "Connecting to " << pSource->endpoint << " to download " << fileInfo_->title() << std::endl;

	++momentDlrs_;
	Downloader::Ptr pDownloader(new Downloader(*this, pSource->endpoint));
	downloaders_.insert(pDownloader);
	pDownloader->connect(bind(&Download::on_connected, shared_from_this(), _1, pDownloader));
}

void Download::on_connected(const bs::error_code& err, Downloader::Ptr p)
{
	verb2::dl << "Downloader " << p->endpoint() << " on_connect: " << err.message() << std::endl;

	if(err) 
	{
#warning ("restore push");
		sources_[p->endpoint()]->connectAfter = now() + 5 * 60;
		downloaders_.erase(p);
	}
	else assign_task(p);
}

void Download::FileUpdated()
{
	if(work_.Busy()) return;

	const Integrity s = pFileMap_->status();

	if(s == Integrity::VALID || s == Integrity::INVALID)
	{
		assert(!work_.Busy());
		CloseDownloaders();
		FileComplete();
	}
	else if(s == Integrity::FULL)
	{
		CloseDownloaders();
		status_ = HASH;
		file_.Sync();
		work_.Run(async_hash::Task(fileInfo_->path, Hashes::Mask::ANY, ByteRange(0, fileInfo_->size),
					boost::bind(&Download::Hashed, this, _1)));
	}

	validate(); // TODO put somewhere else
}

void Download::validate()
{
	if(fileInfo_->tigerTree.empty())
		return;

	const file_offset_t versize = fileInfo_->tigerTree.minimalRange();

	ByteRange r;
	for(FileMap::iterator i = pFileMap_->begin(); r.empty() && i != pFileMap_->end(); ++i)
	{
		if(i->color() != Integrity::FULL)
			continue;

		file_offset_t offset = i->first();
		if(offset % versize) offset += versize - offset % versize;
		assert(offset % versize == 0);
		if(offset > i->last()) continue;

		FileMap::iterator next = i;
		++next;
		file_offset_t length = (next == pFileMap_->end() ? i->last() - offset + 1 : versize);
		length = std::min(length, versize);

		if(offset + length - 1 <= i->last())
			r.set(offset, length);
	}

	if( !r.empty() )
	{
		file_.Sync();
		work_.Run(async_hash::Task(fileInfo_->path, Hashes::Mask::TTR, r, boost::bind(&Download::Hashed, this, _1)));
	}

}

void Download::DetachMe()
{
	work_.Abort();
	CloseDownloaders();
	manager_.Detach(shared_from_this());
}

void Download::FileComplete()
{
	std::string name = fileInfo_->title();
	if(name.empty()) name = DefaultURN();
	if(pFileMap_->status() == Integrity::INVALID)
	{
		verb1::dl << "File " << name << " has been downloaded, but may be corrupted. Moving." << std::endl;
		name = "CORRUPTED_" + name;
	}
	else
	{
		assert(pFileMap_->status() == Integrity::VALID);
		verb1::dl << "File " << name << " has been successfully downloaded. Moving." << std::endl;
	}

	status_ = MOVE;
	file_.Sync();
	std::string newName = MakeAvailableName(app::settings()->general.complete + "/" + name);
	verb1::dl << "Copying file " << fileInfo_->path << " to " << newName << std::endl;
	work_.Run(async_copy::Task(fileInfo_->path, newName, boost::bind(&Download::Copied, this, _1)));
}

void Download::Copied(const async_copy::Result& result)
{
	if(result.status == async_copy::GOOD)
	{
		assert(FileSystem::Exists(result.to));
		Stop();
		try 
		{ 
			Unlink(InfPath());

			app::GetFileMgr()->Transfer(result.from, result.to); 
			share::inst().finalize(fileInfo_, result.to);
			assert(fileInfo_->partial == INVALID_ID);

			History::Download hist(result.to, fileInfo_->size);
			app::history()->Add(hist);

			verb1::dl << "File " << result.to << " is ready to use" << std::endl;

			Unlink(result.from);

		}
		catch ( std::exception& e )
		{
			verb1::dl << "File moving error. Transfer problem: " << e.what() << std::endl;
			DetachMe();
		}
		//fileInfo_.Path(result.to);
		DetachMe();
	}
	else
	{
		verb1::dl << "File copy error. From: " << result.from << " to: " << result.to << " error: " << result.message << std::endl;
		status_ = ERROR;
	}
}

void Download::Hashed(const async_hash::Result& result)
{
	assert(!work_.Busy());
	ByteRange r = result.range;

	if(result.status == async_hash::FILE_ERROR)
	{
		verb1::dl << "ERROR during part hash " << r.first() << "-" << r.last() << std::endl;
		return;
	}

	assert(result.status == async_hash::GOOD);

	bool match = false;
	if(r.length() == fileInfo_->size)
	{
		assert(r.offset() == 0);

		match |= !result.sha1.empty() && result.sha1 == fileInfo_->sha1; 
		match |= !result.ttr.empty() && result.ttr == fileInfo_->ttr; 
		match |= !result.md5.empty() && result.md5 == fileInfo_->md5; 
		match |= !result.ed2k.empty() && result.ed2k == fileInfo_->ed2k; 

	}
	else
	{
		assert(!result.ttr.empty());
		match = result.ttr == Hashes::TTR(fileInfo_->tigerTree.get(r.offset(), r.length()));
	}

	if(match)
	{
	//	verb.bas << "Setting range VALID: " << r.First() << "-" << r.Last() << verb.flush;
		pFileMap_->set_valid(r);
	}
	else
	{
		verb2::dl << "Invalidating " << fileInfo_->title() << " Range: " << r.first() << "-" << r.last() << std::endl;
	//	verb.bas << result.ttr.ToString() << verb.flush;
	//	verb.bas << fileInfo_.tigerTree.Get(r).ToString() << verb.flush;
		pFileMap_->set_invalid(r);
	}

	FileUpdated();
}

void Download::on_tiger(const bs::error_code& err, BytesBufferPtr buf, Downloader::Ptr p)
{
	verb2::dl << "Downloader " << p->endpoint() << " on_tiger: " << err.message() << std::endl;

	if(err)
	{
		handle_error(err, p);
		return;
	}

	try
	{
		TigerTree t;
		t.fromBytes(buf->bytes(), buf->size(), fileInfo_->size);
		share::FileInfo f = *fileInfo_;
		f.tigerTree = t;
		share::inst().update(f);

		verb2::dl << "Got valid tiger tree. Minimal range: " << t.minimalRange() << std::endl;
		//pFileMap_->SetVerificationSize(t.minimalRange());
	}
	catch (std::exception& err)
	{
		verb2::dl << "Failed to import tiger tree: " << err.what() << std::endl;
	}

	assign_task(p);
}

void Download::downloaders_tick()
{
	using namespace dl;

	std::set<Downloader::Ptr> ptrs(downloaders_.begin(), downloaders_.end());

	foreach(Downloader::Ptr p, ptrs) 
	{
		const std::time_t timestamp = p->traf().last_activity();

		switch(p->state())
		{
			case dlr_state::QUEUED:
			{
				if(since(timestamp) > std::time_t(p->queue().pollMin) + 3)
					assign_task(p);
				break;
			}
			case dlr_state::CONNECT:
			case dlr_state::TRANSFER:
			case dlr_state::CHAT:
			{
				if(since(timestamp) > 5)
				{
					verb2::dl << "Downloader " << p->endpoint() << " stalled " << std::endl;
					p->close();
					downloaders_.erase(p);
				}
				break;
			}
			case dlr_state::IDLE:
			case dlr_state::CLOSED:
			{}
		}
	}
}

void Download::OnTimer( std::time_t now )
{
	//std::cout << Downloader::Count() << std::endl;
	if(status_ == TRANSFER)
	{
//		std::vector<Downloader::Ptr> ptrs;
//		ptrs.reserve(downloaders_.size());
//		std::copy(downloaders_.begin(), downloaders_.end(), std::back_inserter(ptrs));
		downloaders_tick();

		assert(searcher_.attached());
		std::vector<srch::Result> results;
		searcher_.dumpResults(std::back_inserter(results));
		searcher_.clear();
		foreach(const srch::Result& r, results)
			AddSource(r.host);

		if(moment_ != app::now())
		{
			moment_ = app::now();
			momentDlrs_ = 0;
		}

		if(AllowDownloader()) ConnectSource();

		if(periodSave_.set()) SaveParams();
	}
}

/*
void Download::Detach(Downloader::Ptr p)
{
	if(p->CompletedTasks() == 0)
	{
		sources_[p->endpoint()]->connectAfter = now() + SOURCE_REST_TIME;

		if(!p->Pushed()) Push(p->endpoint());
	}

	downloaders_.erase(p);
}
*/


void Download::assign_task(Downloader::Ptr p)
{
	verb2::dl << "Assigning task to: " << p->endpoint() << std::endl;

	bool assigned = false;

	if(!p->tiger_uri().empty() && fileInfo_->tigerTree.empty())
	{
		verb2::dl << "Assigning tiger fetch: " << p->endpoint() << std::endl;
		HttpTask t(HttpTask::FETCH_TIGER, p->tiger_uri());
		t.accept_type = "application/tigertree-breadthfirst";
		BytesBufferPtr buf(new BytesReceiveBuffer);
		p->fetch(t, *buf, bind(&Download::on_tiger, shared_from_this(), _1, buf, p));
		assigned = true;
	}
	else
	{
		verb2::dl << "Assigning file fetch: " << p->endpoint() << std::endl;
		std::string uri = sources_[p->endpoint()]->uri;
		if(uri.empty()) uri = "/uri-res/N2R?urn:" + DefaultURN();
		HttpTask t(HttpTask::FETCH_FILE, uri);
		ByteRange r = range_destribute_.select_range(p);
		if(!r.empty()) 
		{
			t.range = r;
			FileBufferPtr buf(new FileReceiveBuffer(file_));
			p->fetch(t, *buf, bind(&Download::on_file, shared_from_this(), _1, buf, p));
			assigned = true;
		}
	}

	if(!assigned) 
	{
		verb2::dl << "No work for: " << p->endpoint() << std::endl;
		p->close();
		downloaders_.erase(p);
	}
	/*
	//if(status_ == TRANSFER && p->task() == Downloader::FETCH_FILE)
	FileUpdated(); //TODO optimize that

	if(status_ == TRANSFER)
	{
		if(p->HasTiger() && fileInfo_->tigerTree.empty())
			p->FetchTiger();
		else 
		{
			if(!fetch_file(p))
			{
				p->Close();
				downloaders_.erase(p);
			}
		}
	}
	else assert(downloaders_.empty());
	*/
}

/*
bool Download::fetch_file(Downloader::Ptr p)
{
		//else if(pFileMap_->status() & (integrity::EMPTY | integrity::INVALID) )
	std::string uri = sources_[p->endpoint()]->uri;
	if(uri.empty()) uri = "/uri-res/N2R?urn:" + DefaultURN();

	ByteRange r = range_destribute_.select_range(p);

	if(r.empty()) return false;

//	pFileMap_->set_write(r);
	p->fetch_file(uri, file_, r);
	return true;
}
*/

std::string Download::DefaultURN() const
{
	if(!fileInfo_->sha1.empty() )
		return "sha1:" + fileInfo_->sha1.toString();
	if(!fileInfo_->ed2k.empty())
		return "ed2k:" + fileInfo_->ed2k.toString();
	if(!fileInfo_->ttr.empty())
		return "ttr:" + fileInfo_->ttr.toString();
	if(!fileInfo_->md5.empty())
		return "md5:" + fileInfo_->md5.toString();
	return std::string();
}

std::string Download::InfPath()
{
	return app::settings()->general.incomplete + "/inf/" + FileName(fileInfo_->path) + ".inf";
}

void Download::LoadParams()
{
	std::ifstream f(InfPath().c_str());

	std::string line;
	while(std::getline(f, line))
	{
		std::stringstream ss(line);
		std::string first;
		if( !(ss >> first) ) continue;

		if(boost::iequals(first, "priority"))
			ss >> priority_;
		else if(boost::iequals(first, "status"))
		{
			std::string second;
			ss >> second;
			if(boost::equals(second, "paused")) status_ = PAUSE;
			else status_ = STOP;
		}
		else if(boost::iequals(first, "map"))
		{
			FileMap fmap;
			try { fmap.from_stream(ss); }
			catch (std::runtime_error&)
			{
				verb1::dl << "Filemap load error from " << InfPath() << std::endl;
				continue;
			}

			/*
			if(!pFileMap_)
			{
				verb1::dl << "Loaded file map. File is not ready. Fixing." << std::endl;
				OnFileSize(fmap.FileSize());
			}

			if(fmap.FileSize() != pFileMap_->FileSize())
			{
				verb1::dl << "Size of loaded file map differs from file size. File will be redownloaded." << std::endl;
				continue;
			}
			*/

			*pFileMap_ = fmap;
			range_destribute_.set_map(pFileMap_);

			//if(!fileInfo_->tigerTree.empty())
			//	pFileMap_->SetVerificationSize(fileInfo_->tigerTree.minimalRange());
		}
		else if(iequals(first, "source"))
		{
			std::string addr;
			ss >> addr;
			SourceHost src;
			if(src.endpoint.fromString(addr))
				AddSource(src);
		}
	}
}

void Download::SaveParams()
{
	std::ofstream f(InfPath().c_str());

	if(!f.good())
	{
		verb1::dl << "Can't open file for writing: " << InfPath() << std::endl;
		return;
	}

	f << "priority " << priority_ << std::endl;
	
	f << "status ";
	switch (status_)
	{
		case PAUSE: f << "paused"; break;
		default: f << "transfer";
	}
	f << std::endl;

	if(!pFileMap_->empty())
	{
		f << "map ";
		pFileMap_->to_stream(f);
		//pFileMap_->ToStream(f);
		f << std::endl;
		/*
		std::cout << "TEST FILEMAP SERIALIZATION" << std::endl;
		std::stringstream s;
		pFileMap_->ToStream(s);
		FileMap fmap;
		fmap.FromStream(s);
		std::stringstream ss;
		fmap.ToStream(ss);
		assert(s.str() == ss.str());
		*/
	}

	for(Sources::iterator i = sources_.begin(); i != sources_.end(); ++i)
	{
		f << "source " << i->first << std::endl;
	}

	f.close();
}

uint Download::AvrRate() const
{
	uint rate = 0;
	for(Downloaders::iterator i = downloaders_.begin(); i != downloaders_.end(); ++i)
		rate += (*i)->traf().rate();

	return rate;
}

void Download::Resume()
{
	if( !(status_ == STOP || status_ == PAUSE) ) 
		throw BadStatus("Download is not stopped or paused");

	//assert(status_ == STOP || status_ == PAUSE);
	try
	{ 
		file_ = app::GetFileMgr()->Open(fileInfo_->path, fio::RW); 

		srch::Criteria crt;
		crt.sha1 = fileInfo_->sha1;
		crt.ttr = fileInfo_->ttr;
		crt.md5 = fileInfo_->md5;
		crt.ed2k = fileInfo_->ed2k;

		searcher_ = SearchMan::inst().create(crt, srch::AUTO);
	}
	catch (std::exception& e)
	{
		verb1::dl << "Download resume error: " << e.what() << std::endl;
		status_ = ERROR;
		return;
	}

	status_ = TRANSFER;

	FileUpdated();
}

void Download::Stop()
{
	SearchMan::inst().detach(searcher_);
	CloseDownloaders();
	CancelTasks();
	SaveParams();
	status_ = STOP;
}

void Download::CloseDownloaders()
{

	for(Downloaders::iterator i = downloaders_.begin(); i != downloaders_.end(); ++i)
	{
		//if(p->task() == Downloader::FETCH_FILE)
		//	cancel_write(p->range());
		(*i)->close();
	}
	downloaders_.clear();
}

void Download::CancelTasks()
{
	work_.Abort();
}

void Download::AddSource(const SourceHost& source)
{
	Sources::iterator i = sources_.find(source.endpoint);
	if(i == sources_.end())
		sources_[source.endpoint] = SourceHostEx::Ptr(new SourceHostEx(source));
	else
	{
		i->second->hubs = source.hubs;
		i->second->guid = source.guid;
	}
}

} // namespace dl
	
