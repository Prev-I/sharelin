/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011 Andrey Stroganov <savthe@gmail.com>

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
#include <iomanip>
#include <fstream>

#include <boost/bind.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/algorithm/string.hpp>

#include "manager.hpp"
#include "conv/conv.hpp"
#include "foreach.hpp"
#include "../asynctaskserver.hpp"
#include "../filesystem.hpp"
#include "../app.hpp"
#include "../appdefs.hpp"
#include "../log.hpp"
#include "error.hpp"
#include "storage.hpp"
#include "localqht.hpp"

using boost::lexical_cast;
using boost::bad_lexical_cast;
using boost::iequals;
using boost::trim_copy;
using boost::istarts_with;

namespace share {

const std::time_t HASH_VALID_TIME = 7 * 24 * 2600;


} //namespace share

namespace share {

Manager::Manager(Storage* pStorage, LocalQht* pQht):
	pStorage_(pStorage),
	pQht_(pQht),
	periodSync_(boost::posix_time::minutes(3 * 60)),
	periodSave_(boost::posix_time::minutes(10)),
	nextTask_(SYNC),
	syncer_(app::io(), pStorage)
{
}

Manager::~Manager()
{
}

void Manager::start()
{
	work_.Attach(app::GetTaskServer());
	logger::bas << "Starting share manager" << std::endl;
	load();
	logger::bas << "We have " << pStorage_->size() << " file(s) in share." << std::endl;
	if(pStorage_->empty())
		logger::bas << "We should share something to support the G2 network." << std::endl; 
	syncer_.run(app::settings()->share.folders.begin(), app::settings()->share.folders.end());
}

void Manager::Sync()
{
	logger::bas << "Scanning shared folders" << std::endl;
	ShareSync::Task t(boost::bind(&Manager::OnPathsSynced, this, _1));

	foreach(const std::string& path, app::settings()->share.folders)
	{
		if(FileSystem::Exists(path))
			t.Scan(path);
		else
			logger::bas << "Shared path doesn't exist: " << path << std::endl;
	}

	Container v;
	pStorage_->dump(std::back_inserter(v));
	foreach(WeakInfo p, v)
		if(p->partial == 0) t.Validate(p->path);

	work_.Run(t);

	nextTask_ = HASH;
}

void Manager::OnPathsSynced(const ShareSync::Result& result)
{
	logger::bas << "Shared folders scanned. Applying changes." << std::endl;

	if(!result.errors.empty())
	{
		logger::bas << "There were following errors during folders scan: " << std::endl;
		foreach(const ShareSync::Error& e, result.errors)
			logger::bas << e.path << " => " << e.message << std::endl;
	}

	uint removedCounter = 0;
	uint createdCounter = 0;

	foreach(const std::string& s, result.removed)
	{
		if (WeakInfo w = pStorage_->find<tag::path>(s))
		{
			pStorage_->remove(w);
			++removedCounter;
		}
	}

	foreach(const std::string& s, result.created)
	{
		try
		{
			if(FileSystem::IsRegularFile(s))
			{
				FileInfo f(s);
				pStorage_->add(f);
				pQht_->update(f);
				++createdCounter;
			}
		}
		catch(std::exception& e)
		{
			logger::bas << "There was a problem while adding " << s << " to the share => " << e.what() << std::endl;
		}
	}

	logger::bas << "New: " << createdCounter << std::endl;
	logger::bas << "Removed: " << removedCounter << std::endl;
	logger::bas << "Total: " << pStorage_->size() << std::endl;

	save();
}

void Manager::HashSomething()
{
	if( work_.Busy() ) return;

	const std::time_t now = app::now();

	Container v;
	pStorage_->dump(std::back_inserter(v));

	Container::iterator i;
	for(i = v.begin(); i != v.end(); ++i)
	{
		WeakInfo p = *i;
		if(boost::starts_with(p->path, app::settings()->general.incomplete))
			continue;

		if (now - p->hashed > HASH_VALID_TIME)
		{
			logger::bas << "Hashing file: " << p->path << std::endl;
			FileRange range(0, FileSystem::FileSize(p->path));
			const uint rate = app::settings()->share.hashRate * 1024 * 1024;
			work_.Run( async_hash::Task(p->path, Hashes::Mask::ANY, range, boost::bind(&Manager::OnHashed, this, _1), rate));
			break;
		}
	}

	if(i == v.end())
	{
		nextTask_ = NOTASK;
		pQht_->clear();
		for(i = v.begin(); i != v.end(); ++i)
			pQht_->update(**i);
	}

}

void Manager::OnHashed(const async_hash::Result& result)
{
	logger::bas << "File " << result.path << " hashed. Rate: " << std::setprecision(2) << double(result.rate) / (1024*1024) << " Mbps" << std::endl;

	WeakInfo w = pStorage_->find<tag::path>(result.path); 

	if(!w)
	{
		logger::bas << "FIXME: item not found after hashing: " << result.path << std::endl;
		return;
	}

	FileInfo f = *w;
	f.sha1 = result.sha1;
	f.ttr = result.ttr;
	f.ed2k = result.ed2k;
	f.md5 = result.md5;
	f.hashed = app::now();
	f.size = result.range.length();

	pStorage_->replace(f);
	pQht_->update(f);

}

void Manager::tick()
{
	if(periodSync_.set()) nextTask_ = SYNC;
	if(!work_.Busy() && periodSync_.set())
		Sync();

	if( periodSave_.set() )
		save();

	if(work_.Busy()) return;

	switch(nextTask_)
	{
		case NOTASK: break;
		case SYNC: Sync(); break;
		case HASH: HashSomething(); break;
		case RESCAN: break;
	}

}

void Manager::shutdown()
{
	save();
}

bool Manager::load()
{
	const std::string fname = app::home() + "/share.dat";

	std::ifstream fin(fname.c_str());
	if(!fin) return false;

	std::string line;
	int lineNum = 0;
	while(fin)
	{
		while(std::getline(fin, line) && !boost::iequals(line, "[file]")) ++lineNum;
		
		FileInfo f;

		std::string strTiger;
		while(std::getline(fin, line) && !boost::iequals(line, "[/file]"))
		{
			++lineNum;
			std::string::size_type sep = line.find(":");
			if(sep == std::string::npos) continue;
			std::string first = trim_copy(line.substr(0, sep));
			std::string second = trim_copy(line.substr(sep + 1));

			try
			{
				if(iequals(first, "path"))
					f.path = second;
				else if(iequals(first, "name"))
					f.name = second;
				else if(iequals(first, "sha1"))
					f.sha1.fromString(second);
				else if(iequals(first, "ttr"))
					f.ttr.fromString(second);
				else if(iequals(first, "md5"))
					f.md5.fromString(second);
				else if(iequals(first, "ed2k"))
					f.ed2k.fromString(second);
				else if(iequals(first, "hits"))
					f.hits = lexical_cast<uint>(second);
				else if(iequals(first, "size"))
					f.size = lexical_cast<int64>(second);
				else if(iequals(first, "requests"))
					f.requests = lexical_cast<uint>(second);
				else if(iequals(first, "hashed"))
					f.hashed = lexical_cast<std::time_t>(second);
				else if(iequals(first, "tigertree"))
					strTiger = second;
				else 
					logger::bas << "Unknown field: " << first << std::endl;
			}
			catch(std::exception& err)
			{
				logger::bas << "share.dat: " << lineNum << ": " << err.what() << std::endl;
			}
		}

		if(f.path.empty()) continue;

		if(f.size > 0 && !strTiger.empty())
		{
			std::vector<char> v;
			conv::Base32::decode(strTiger.begin(), strTiger.end(), std::back_inserter(v));
			try
			{
				f.tigerTree.fromBytes(v.begin(), v.size(), f.size);
			}
			catch (TigerTree::Invalid& e)
			{
				logger::bas << "Tiger tree for " << f.path << " is invalid." << std::endl;
			}
		}

		pStorage_->add(f);
		pQht_->update(f);
	}
	fin.close();

	return true;
}

bool Manager::save()
{
	const std::string fname = app::home() + "/share.dat";

	Container ptrs;
	pStorage_->dump(std::back_inserter(ptrs));

	std::ofstream f(fname.c_str());
	if(!f) return false;

	for(uint i = 0; i < ptrs.size(); ++i)
	{
		WeakInfo p = ptrs[i];
		f << "[file]" << std::endl;
		f << "path: " << p->path << std::endl;
		f << "name: " << p->name << std::endl;
		f << "sha1: " << p->sha1.toString() << std::endl;
		f << "ttr: " << p->ttr.toString() << std::endl;
		f << "md5: " << p->md5.toString() << std::endl;
		f << "ed2k: " << p->ed2k.toString() << std::endl;
		f << "size: " << p->size << std::endl;
		f << "hashed: " << p->hashed << std::endl;
		f << "hits: " << p->hits << std::endl;
		f << "requests: " << p->requests << std::endl;
		std::vector <char> v; 
		v.reserve(p->tigerTree.sizeInBytes());
		p->tigerTree.toBytes(std::back_inserter(v));
		std::string s;
		conv::Base32::encode(v.begin(), v.end(), std::back_inserter(s));
		f << "tigertree: " << s << std::endl;
		f << "[/file]" << std::endl;
	}
	f.close();

	return true;
}

} //namespace share

