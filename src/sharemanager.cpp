/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2010 Andrey Stroganov <savthe@gmail.com>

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

#include "sharemanager.hpp"
#include <boost/bind.hpp>
#include <vector>
#include "settings.hpp"
#include "verbose.hpp"
#include <fstream>
#include <boost/lexical_cast.hpp>
#include <boost/algorithm/string.hpp>
#include "conv/conv.hpp"
#include "foreach.hpp"
#include "sharecache.hpp"
#include "asynctaskserver.hpp"
#include "filesystem.hpp"
#include "system.hpp"

using boost::lexical_cast;
using boost::bad_lexical_cast;
using boost::iequals;
using boost::trim_copy;
using boost::istarts_with;

namespace share {

Manager::Manager():
	periodSync_(Time::Minutes(60)),
	qhtTime_(0),
	periodSave_(Time::Minutes(10))
{
}

void Manager::Start()
{
	verb.bas << "Starting share manager" << verb.flush;
	Load();
	verb.bas << "We have " << cache_.Size() << " file(s) in share." << verb.flush;
	if(cache_.Empty())
		verb.bas << "We should share something to support the G2 network." << verb.flush; 
}

ManagedInfo Manager::GetByHashes(const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::ED2K& ed2k, const Hashes::MD5& md5)
{
	if( !sha1.Empty() )
	{
		try { return Get<tags::sha1>(sha1); } 
		catch(NotFound&) {}
	}

	if( !ttr.Empty() )
	{
		try { return Get<tags::ttr>(ttr); } 
		catch(NotFound&) {}
	}
	
	if( !ed2k.Empty() )
	{
		try { return Get<tags::ed2k>(ed2k); } 
		catch(NotFound&) {}
	}

	if( !md5.Empty() )
	{
		try { return Get<tags::md5>(md5); } 
		catch(NotFound&) {}
	}

	throw NotFound();
}

ManagedInfo Manager::GetByUrn( const std::string& urn )
{
	std::cout << "URN: " << urn << std::endl;
	try
	{
		const std::size_t pos = urn.find_last_of( ':' );
		if( pos == std::string::npos ) throw NotFound();

		if( istarts_with( urn, "urn:sha1:" ) || istarts_with( urn, "sha1:" ) )
			return Get< tags::sha1 >( Hashes::SHA1( urn.substr( pos + 1 ) ) );

		if( istarts_with( urn, "urn:ttr:" ) || istarts_with( urn, "ttr:" ) )
			return Get< tags::ttr >( Hashes::TTR( urn.substr( pos + 1 ) ) );

		if( istarts_with( urn, "urn:ed2k:" ) || istarts_with( urn, "ed2k:" ) )
			return Get< tags::ed2k >( Hashes::ED2K( urn.substr( pos + 1 ) ) );

		if( istarts_with( urn, "urn:md5:" ) || istarts_with( urn, "md5:" ) )
			return Get< tags::md5 >( Hashes::MD5( urn.substr( pos + 1 ) ) );

		throw NotFound();
	}
	catch( std::exception& ) { throw NotFound(); }
	
	return ManagedInfo();
}

void Manager::Sync()
{
	verb.bas << "Scanning shared folders" << verb.flush;
	sync::Task t(boost::bind(&Manager::OnPathsSynced, this, _1));

	foreach(const std::string& path, System::GetSettings()->share.folders)
	{
		if(FileSystem::Exists(path))
			t.Scan(path);
		else
			verb.bas << "Shared path doesn't exist: " << path << verb.flush;
	}

	std::vector<FileInfoPtr> ptrs;
	cache_.Dump(std::back_inserter(ptrs));
	foreach(FileInfoPtr p, ptrs)
		if(p->partial == 0) t.Validate(p->path);

	System::GetTaskServer()->Add(t);
}

void Manager::OnPathsSynced(const sync::Result& result)
{
	verb.bas << "Shared folders scanned. Applying changes." << verb.flush;

	uint removedCounter = 0;
	uint createdCounter = 0;

	foreach(const std::string& s, result.removed)
	{
		if(FileSystem::IsRegularFile(s))
		{
			Remove(s);
			++removedCounter;
		}
	}

	foreach(const std::string& s, result.created)
	{
		if(FileSystem::IsRegularFile(s))
		{
			FileInfo info;
			info.path = s;
			Add(info);
			++createdCounter;
		}
	}

	verb.bas << "New: " << createdCounter << verb.flush;
	verb.bas << "Removed: " << removedCounter << verb.flush;
	verb.bas << "Total: " << cache_.Size() << verb.flush;

	Save();

	HashSomething();
}

void Manager::HashSomething()
{
	if( task_.Valid() ) return;

	const std::time_t now = std::time(0);
	bool found = false;
	for(Cache::iterator i = cache_.begin(); i != cache_.end(); ++i)
	{
		FileInfoPtr p = i->pInfo;
		if(boost::starts_with(p->path, System::GetSettings()->general.incomplete))
			continue;

		if(now - p->hashed > HASH_VALID_TIME)
		{
			found = true;
			verb.bas << "Hashing file: " << p->path << verb.flush;
			FileRange range(0, FileSystem::FileSize(p->path));
			task_ = System::GetTaskServer()->Add(
					async_hash::Task(p->path, Hashes::Mask::ANY, range, boost::bind(&Manager::OnHashed, this, _1)));
			break;
		}
	}

	if(!found)
	{
		qht_.Reset();
		for(Cache::iterator i = cache_.begin(); i != cache_.end(); ++i)
			UpdateQHT(i->pInfo);
	}
}

void Manager::OnHashed(const async_hash::Result& result)
{
	task_.Reset();

	verb.bas << "File " << result.path << " hashed." << verb.flush;
	try
	{
		FileInfoPtr p = cache_.Get<tags::path>(result.path);

		p->sha1 = result.sha1;
		p->ttr = result.ttr;
		p->ed2k = result.ed2k;
		p->md5 = result.md5;
		p->hashed = std::time(0);
		p->size = result.range.Length();

		cache_.Update(p);
		UpdateQHT(p);

	}
	catch (std::exception&) {}
	HashSomething();
}

void Manager::UpdateQHT(FileInfoPtr p)
{
	qht_.AddExact("urn:sha1:" + p->sha1.ToString()); 
	qht_.AddExact("urn:ttr:" + p->ttr.ToString()); 
	qht_.AddExact("urn:tree:tiger/:" + p->ttr.ToString()); 
	qht_.AddExact("urn:ed2k:" + p->ed2k.ToString()); 
	qht_.AddExact("urn:md5:" + p->md5.ToString()); 
	qhtTime_ = std::time(0);
}

void Manager::OnTimer(std::time_t now)
{
	if(!task_.Valid() && periodSync_.Set())
		Sync();

	if( periodSave_.Set() )
		Save();
	/*
	if(periodWatchPointers_.Set())
	{
		for(PtrsContainer::iterator i = inuse_.begin(); i != inuse_.end();)
		{
			cache_.Update(*i);
			if(i->unique())
			{
				ptrs_.insert(*i);
				PtrsContainer::iterator next = i;
				++next;
				inuse_.erase(i);
				i = next;
			}
			else ++i;
		}
	}
	*/
}

void Manager::Shutdown()
{
	Save();
}
/*
void Manager::Attach(FileInfoPtr pInfo, EventsSubscriber* pSubscriber)
{
	subscribers_[pInfo].insert(pSubscriber);
}
*/

ManagedInfo Manager::Add(const FileInfo& info)
{
	FileInfoPtr p(new FileInfo(info));
	p->id = idgen_.Get();
	cache_.Add(p);
	return ManagedInfo(p, this);
}

ManagedInfo Manager::Add(const std::string& path)
{
	FileInfo inf;
	inf.path = path;
	return Add(inf);
}

void Manager::Remove(ID id)
{
	cache_.Remove(cache_.Get<tags::id>(id));
	//Notify(p, FILE_REMOVED);
	//subscribers_.erase(p);
}

void Manager::Remove(const std::string& path)
{
	cache_.Remove(cache_.Get<tags::path>(path));
}

void Manager::Update(FileInfoPtr p)
{
}

void Manager::Recache(FileInfoPtr p)
{
	cache_.Update(p);
}

/*FileInfoPtr Manager::FindByPath(const std::string& path)
{
	//return Find<tags::path>(path);
	PtrsContainer::iterator i;

	for(i = ptrs_.begin(); i != ptrs_.end(); ++i)
		if((*i)->path == path) break;

	if(i == ptrs_.end()) throw NotFound();

	return *i;
}
*/

/*
void Manager::Detach(FileInfoPtr pInfo, EventsSubscriber* pSubscriber)
{
	SubscribersContainer::iterator i = subscribers_.find(pInfo);
	if(i != subscribers_.end())
	{
		i->second.erase(pSubscriber);
		if(i->second.empty())
			subscribers_.erase(i);
	}
}

void Manager::Notify(FileInfoPtr p, int event)
{
	SubscribersContainer::iterator i = subscribers_.find(p);
	if(i != subscribers_.end())
	{
		std::vector<EventsSubscriber*> ptrs(i->second.begin(), i->second.end());
		std::for_each(ptrs.begin(), ptrs.end(), boost::bind(&EventsSubscriber::OnEvent, _1, event));
	}
}
*/

/*
FileInfoPtr Manager::GetInfo(ID id)
{
	SharedFiles::iterator i = files_.find(id);

	if(i != files_.end()) return i->second;
	else throw NotFound();	
}*/

bool Manager::Load()
{
	const std::string fname = System::GetSettings()->general.appHome + "/share.dat";

	std::ifstream f(fname.c_str());
	if(!f) return false;

	std::string line;
	int lineNum = 0;
	while(f)
	{
		while(std::getline(f, line) && !boost::iequals(line, "[file]")) ++lineNum;
		
		FileInfoPtr p(new FileInfo);

		std::string strTiger;
		while(std::getline(f, line) && !boost::iequals(line, "[/file]"))
		{
			++lineNum;
			std::string::size_type sep = line.find(":");
			if(sep == std::string::npos) continue;
			std::string first = trim_copy(line.substr(0, sep));
			std::string second = trim_copy(line.substr(sep + 1));

			try
			{
				if(iequals(first, "path"))
					p->path = second;
				else if(iequals(first, "name"))
					p->name = second;
				else if(iequals(first, "sha1"))
					p->sha1.FromString(second);
				else if(iequals(first, "ttr"))
					p->ttr.FromString(second);
				else if(iequals(first, "md5"))
					p->md5.FromString(second);
				else if(iequals(first, "ed2k"))
					p->ed2k.FromString(second);
				else if(iequals(first, "hits"))
					p->hits = lexical_cast<uint>(second);
				else if(iequals(first, "size"))
					p->size = lexical_cast<int64>(second);
				else if(iequals(first, "requests"))
					p->requests = lexical_cast<uint>(second);
				else if(iequals(first, "hashed"))
					p->hashed = lexical_cast<std::time_t>(second);
				else if(iequals(first, "tigertree"))
					strTiger = second;
				else 
					verb.bas << "Unknown field: " << first << verb.flush;
			}
			catch(std::exception& err)
			{
				verb.bas << "share.dat: " << lineNum << ": " << err.what() << verb.flush;
			}
		}

		if(p->path.empty()) continue;

		if(p->size > 0 && !strTiger.empty())
		{
			std::vector<char> v;
			Conv::Base32::Decode(strTiger.begin(), strTiger.end(), std::back_inserter(v));
			p->tigerTree.FromBytes(v, p->size);
		}

		p->id = idgen_.Get();
		cache_.Add(p);
		UpdateQHT(p);
	}
	f.close();

	return true;
}

bool Manager::Save()
{
	const std::string fname = System::GetSettings()->general.appHome + "/share.dat";

	std::vector<FileInfoPtr> ptrs;
	cache_.Dump(std::back_inserter(ptrs));

	std::ofstream f(fname.c_str());
	if(!f) return false;

	for(uint i = 0; i < ptrs.size(); ++i)
	{
		FileInfoPtr p = ptrs[i];
		f << "[file]" << std::endl;
		f << "path: " << p->path << std::endl;
		f << "name: " << p->name << std::endl;
		f << "sha1: " << p->sha1.ToString() << std::endl;
		f << "ttr: " << p->ttr.ToString() << std::endl;
		f << "md5: " << p->md5.ToString() << std::endl;
		f << "ed2k: " << p->ed2k.ToString() << std::endl;
		f << "size: " << p->size << std::endl;
		f << "hashed: " << p->hashed << std::endl;
		f << "hits: " << p->hits << std::endl;
		f << "requests: " << p->requests << std::endl;
		std::vector <char> v; 
		p->tigerTree.ToBytes(v);
		std::string s;
		Conv::Base32::Encode(v.begin(), v.end(), std::back_inserter(s));
		f << "tigertree: " << s << std::endl;
		f << "[/file]" << std::endl;
	}
	f.close();
	return true;
}

} //namespace share
