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
	traf_(*app::GetTraffIn()),
	fetcher_(Fetcher::Ptr(new Fetcher(validator_, sources_))),
	connector_(Connector::Ptr(new Connector(*fetcher_, sources_)))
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

std::vector<Downloader::Ptr> Download::dump_downloaders() const
{
	std::vector<Downloader::Ptr> v;

	foreach(Downloader::Ptr p, fetcher_->downloaders())
		v.push_back(p);
	foreach(Downloader::Ptr p, connector_->downloaders())
		v.push_back(p);

	return v;
}

bool Download::is_transfer() const
{
	return validator_.busy() || fetcher_->active() || connector_->active() || 
		( pFileMap_->status() != Integrity::FULL && pFileMap_->status() != Integrity::VALID );
}

void Download::Cancel()
{
	Stop();
	Unlink(InfPath());
	Unlink(fileInfo_->path);
	share::inst().remove(fileInfo_);
	DetachMe();
}

/*
bool Download::is_connected(ip::Endpoint e) const
{
	for(Downloaders::iterator i = downloaders_.begin(); i != downloaders_.end(); ++ i)
		if((*i)->endpoint() == e)
			return true;
	return false;
}
*/
/*
void Download::Push(ip::Endpoint ep)
{
	if(app::firewalled()) return;

	const Sources::iterator i = sources_.find(ep);
	if(i == sources_.end()) return;
	if(i->guid.trivial()) return;
	if(i->hubs.empty()) return;

	const ip::Endpoint hub = i->hubs[rand() % i->hubs.size()];

	verb2::dl << "Pushing via " << hub << std::endl;
	ip::Endpoint self = app::endpoint();
	g2::Packet push;
	g2::Writer w(push);

	w.Begin(g2::PUSH);

	w.Begin(g2::TO);
	w.Write(i->guid.begin(), 16);
	w.Close(g2::TO);

	w.Pod(self.address.value);
	w.Pod(self.port);

	w.Close(g2::PUSH);
*/
	/*push.payload.write_pod(self.address.value);
	push.payload.write_pod(self.port);
	g2::PacketIterator i = push.packets.add(G2::PacketType::TO);
	i->payload.write(guid.Get(), guid.Get() + 16);
	*/
//	app::g2net()->sendUdp(hub, push);
//}

bool Download::hasSource(Guid guid)
{
	Sources::iterator i = sources_.begin();

	while(i != sources_.end() && i->second.guid != guid) ++i;

	return i != sources_.end();
}

void Download::onGiv(TcpSocketPtr pSock, ip::Endpoint endpoint)
{
//	Sources::iterator i = sources_.find(endpoint);
//
//	if(i == sources_.end() || !AllowDownloader()) return;
	if(status_ != TRANSFER) return;

	Downloader::Ptr p(new Downloader(pSock, endpoint, sources_));
	fetcher_->insert(p);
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
	}
}

/*
bool Download::AllowDownloader() const
{
	return 
		status_ == TRANSFER && 
		app::GetTraffIn()->moment_connections() < DOWNLOADERS_PER_SECOND &&
		Downloader::instances() < app::settings()->net.maxDownloads&&
		!traf_.throttle() && 
		(pFileMap_->status().value() & (Integrity::EMPTY | Integrity::INVALID));
}
*/

/*
void Download::ConnectSource()
{
	Sources::iterator i = sources_.suggest();
	if(i == sources_.end()) return;

	verb2::dl << "Connecting to " << i->endpoint << " to download " << fileInfo_->title() << std::endl;

	Downloader::Ptr pDownloader(new Downloader(*this, i->endpoint));
	downloaders_.insert(pDownloader);
	pDownloader->connect(bind(&Download::on_connected, shared_from_this(), _1, pDownloader));
}

void Download::on_connected(const bs::error_code& err, Downloader::Ptr p)
{
	verb2::dl << "Downloader " << p->endpoint() << " on_connect: " << err.message() << std::endl;
	downloaders_.erase(p);

	if(err) 
	{
		sources_.connect_after(p->endpoint(), now() + 5 * 60);
		Push(p->endpoint());
	}
	else fetcher_->insert(p);
}
*/

void Download::FileUpdated()
{
	if(work_.Busy()) return;

	const Integrity s = pFileMap_->status();

	if(s == Integrity::VALID || s == Integrity::INVALID)
	{
		assert(!work_.Busy());
		FileComplete();
	}
	else if(s == Integrity::FULL)
	{
		status_ = HASH;
		file_.Sync();
		work_.Run(async_hash::Task(fileInfo_->path, Hashes::Mask::ANY, ByteRange(0, fileInfo_->size),
					boost::bind(&Download::Hashed, this, _1)));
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
	assert(r.length() == fileInfo_->size);
	assert(r.offset() == 0);

	match |= !result.sha1.empty() && result.sha1 == fileInfo_->sha1; 
	match |= !result.ttr.empty() && result.ttr == fileInfo_->ttr; 
	match |= !result.md5.empty() && result.md5 == fileInfo_->md5; 
	match |= !result.ed2k.empty() && result.ed2k == fileInfo_->ed2k; 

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

void Download::OnTimer( std::time_t now )
{
	//std::cout << Downloader::Count() << std::endl;
	if(status_ == TRANSFER)
	{
		validator_.tick();
		fetcher_->tick();
		connector_->tick();
//		std::vector<Downloader::Ptr> ptrs;
//		ptrs.reserve(downloaders_.size());
//		std::copy(downloaders_.begin(), downloaders_.end(), std::back_inserter(ptrs));

		assert(searcher_.attached());
		std::vector<srch::Result> results;
		searcher_.dumpResults(std::back_inserter(results));
		searcher_.clear();
		foreach(const srch::Result& r, results)
			add_source(r.host);

//		if(AllowDownloader()) ConnectSource();

		if(periodSave_.set()) SaveParams();

		if(!is_transfer())
			FileUpdated();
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

			//if(!fileInfo_->tigerTree.empty())
			//	pFileMap_->SetVerificationSize(fileInfo_->tigerTree.minimalRange());
		}
		else if(iequals(first, "source"))
		{
			std::string addr;
			ss >> addr;
			SourceHost src;
			if(src.endpoint.fromString(addr))
				add_source(src);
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
		f << "source " << i->second.endpoint << std::endl;
	}

	f.close();
}

uint Download::AvrRate() const
{
	uint rate = 0;

	foreach(Downloader::Ptr p, fetcher_->downloaders())
		rate += p->traf().rate();
	foreach(Downloader::Ptr p, connector_->downloaders())
		rate += p->traf().rate();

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
	validator_.start(fileInfo_->path, pFileMap_);
	validator_.set_tree(fileInfo_->tigerTree);
	fetcher_->start(file_, pFileMap_, fileInfo_);

	FileUpdated();
}

void Download::Stop()
{
	SearchMan::inst().detach(searcher_);
	validator_.stop();
	CloseDownloaders();
	CancelTasks();
	SaveParams();
	status_ = STOP;
}

void Download::CloseDownloaders()
{
//	for(Downloaders::iterator i = downloaders_.begin(); i != downloaders_.end(); ++i)
//		(*i)->close();
//	downloaders_.clear();
	connector_->stop();
	fetcher_->stop();
}

void Download::CancelTasks()
{
	work_.Abort();
}

void Download::add_source(const SourceHost& source)
{
	sources_[source.endpoint] = source;
}

} // namespace dl
	
