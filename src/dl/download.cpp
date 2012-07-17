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
#include "../filemap.hpp"
#include "../asynchash.hpp"
#include "manager.hpp"
#include "../app.hpp"
#include "../history.hpp"
#include "../verb.hpp"
#include "util.hpp"
#include "downloader.hpp"
#include "transfer.hpp"

namespace dl {

using FileSystem::FileName;
using FileSystem::FileSize;
using FileSystem::MakeAvailableName;
using FileSystem::Unlink;

using boost::starts_with;
using boost::iequals;

using util::now;
using util::since;
using namespace dl_state;

Download::Download(Manager& m, Id id):
	manager_(m),
	id_(id),
	pFileMap_(new FileMap),
	state_(STOP),
	priority_(NORMAL),
	work_(app::GetTaskServer()),
	transfer_(new Transfer),
	ticker_(app::io())
{
}

Download::~Download() {}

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

void Download::pause()
{
	Stop();
	state_ = PAUSE;
}

void Download::priority(unsigned n)
{
	if(n > HIGH) throw std::logic_error("Priority is too high");
	priority_ = n;
}

inf::Download Download::info() const 
{
	inf::Download i;

	i.f = *fileInfo_;
	i.file_map = *pFileMap_;
	i.rate = transfer_->rate();
	i.id = id_;
	i.priority = priority_;
	i.state = state_;
	i.sources_count = transfer_->sources().size();

	std::vector<Downloader::Ptr> tmp(transfer_->dump_downloaders());
	foreach(Downloader::Ptr p, tmp)
		i.downloaders.push_back(p->info());

	return i;
}

void Download::cancel()
{
	Stop();
	Unlink(InfPath());
	Unlink(fileInfo_->path);
	share::inst().remove(fileInfo_);
}

bool Download::has_source(Guid guid) const
{
	const Sources& s = transfer_->sources();
	Sources::const_iterator i = s.begin();

	while(i != s.end() && i->second.guid != guid) ++i;

	return i != s.end();
}

void Download::onGiv(TcpSocketPtr pSock, ip::Endpoint endpoint)
{
	if(state_ != TRANSFER) return;
	transfer_->accept(pSock, endpoint);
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
			state_ = ERROR;
			return;
		}
		pFileMap_->init(size);
	}
}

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
		state_ = HASH;
		file_.Sync();
		work_.Run(async_hash::Task(fileInfo_->path, Hashes::Mask::ANY, ByteRange(0, fileInfo_->size),
					boost::bind(&Download::Hashed, this, _1)));
	}
}

void Download::DetachMe()
{
	work_.Abort();
	transfer_->stop();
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

	state_ = MOVE;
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
		state_ = ERROR;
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

void Download::on_transferred()
{
	FileUpdated();
}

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
			if(boost::equals(second, "paused")) state_ = PAUSE;
			else state_ = STOP;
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

void Download::tick()
{
	save();
	ticker_.tick(boost::posix_time::minutes(3), boost::bind(&Download::tick, this));
}

void Download::save()
{

	std::ofstream f(InfPath().c_str());

	if(!f.good())
	{
		verb1::dl << "Can't open file for writing: " << InfPath() << std::endl;
		return;
	}

	f << "priority " << priority_ << std::endl;
	
	f << "status ";
	switch (state_)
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

	for(Sources::const_iterator i = transfer_->sources().begin(); i != transfer_->sources().end(); ++i)
	{
		f << "source " << i->second.endpoint << std::endl;
	}

	f.close();
}

/*
uint Download::AvrRate() const
{
	return transfer_->rate();
}
*/

void Download::resume()
{
	if( !(state_ == STOP || state_ == PAUSE) ) 
		throw BadStatus("Download is not stopped or paused");

	//assert(state_ == STOP || state_ == PAUSE);
	try
	{ 
		file_ = app::GetFileMgr()->Open(fileInfo_->path, fio::RW); 

	}
	catch (std::exception& e)
	{
		verb1::dl << "Download resume error: " << e.what() << std::endl;
		state_ = ERROR;
		return;
	}

	state_ = TRANSFER;
	transfer_->start(file_, pFileMap_, fileInfo_, boost::bind(&Download::on_transferred, this));
	ticker_.tick(boost::posix_time::minutes(3), boost::bind(&Download::tick, this));

	FileUpdated();
}

void Download::Stop()
{
	transfer_->stop();
	ticker_.cancel();
	work_.Abort();
	save();
	state_ = STOP;
}

void Download::add_source(const SourceHost& source)
{
	transfer_->add_source(source);
}

} // namespace dl
	
