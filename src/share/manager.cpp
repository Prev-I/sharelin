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
#include "../app.hpp"
#include "../appdefs.hpp"
#include "../log.hpp"
#include "error.hpp"
#include "storage.hpp"
#include "localqht.hpp"
#include "hasher.hpp"
#include "../verb.hpp"
#include "util.hpp"

using boost::lexical_cast;
using boost::bad_lexical_cast;
using boost::iequals;
using boost::trim_copy;
using boost::istarts_with;

namespace share {

const std::time_t HASH_VALID_TIME = 7 * 24 * 3600;
const std::time_t REHASH_RUN_PERIOD = 3600;


} //namespace share

namespace share {

Manager::Manager(Storage& storage, LocalQht& qht, Hasher& hasher):
	storage_(storage),
	qht_(qht),
	hasher_(hasher),
	syncer_(app::io(), storage),
	periodSync_(boost::posix_time::minutes(60)),
	periodSave_(boost::posix_time::minutes(10)),
	tsRehash_(0)
{
}

Manager::~Manager()
{
}

void Manager::start()
{
	verb1::shr << "Starting share manager" << std::endl;
	load();
	verb1::shr << "We have " << storage_.size() << " file(s) in share." << std::endl;
	if(storage_.empty())
		verb1::shr << "We should share something to support the G2 network." << std::endl; 
	syncer_.run(app::settings()->share.folders.begin(), app::settings()->share.folders.end());
	hasher_.rate(app::settings()->share.hashRate);
}

void Manager::updateSettings()
{
	hasher_.rate(app::settings()->share.hashRate);
	syncer_.run(app::settings()->share.folders.begin(), app::settings()->share.folders.end());
	tsRehash_ = 0;
}

void Manager::hashSomething()
{
	assert(!hasher_.active());

	Container v;
	storage_.dump(std::back_inserter(v));

	bool found = false;

	verb2::shr << "Looking for something to hash" << std::endl;
	const std::time_t now = util::now();
	foreach (WeakInfo w, v)
	{
		if(boost::starts_with(w->path, app::settings()->general.incomplete))
			continue;

		if (now - w->hashed > HASH_VALID_TIME)
		{
			verb1::shr << "Hashing file: " << w->path << std::endl;
			hasher_.run(w);
			found = true;
			break;
		}
	}

	if (!found)
	{
		tsRehash_ = util::now();

		verb2::shr << "Rebuilding qht" << std::endl;
		qht_.clear();
		foreach (WeakInfo w, v)
			qht_.update(*w);
	}

}

void Manager::tick()
{
	if (periodSync_.set()) syncer_.run(app::settings()->share.folders.begin(), app::settings()->share.folders.end());

	if (periodSave_.set()) save();

	if (util::since(tsRehash_) > REHASH_RUN_PERIOD && !hasher_.active()) hashSomething();
}

void Manager::shutdown()
{
	syncer_.stop();
	hasher_.stop();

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

		storage_.add(f);
		qht_.update(f);
	}
	fin.close();

	return true;
}

bool Manager::save()
{
	const std::string fname = app::home() + "/share.dat";

	Container ptrs;
	storage_.dump(std::back_inserter(ptrs));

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

