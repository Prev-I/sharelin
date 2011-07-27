/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#ifndef SHAREMANAGER_HPP
#define SHAREMANAGER_HPP

#include <map>
#include <set>
#include <stdexcept>
#include <list>
#include <ctime>

#include "types.hpp"
#include "sharedefs.hpp"
#include "sharecache.hpp"
#include "period.hpp"
#include "asynctask.hpp"
#include "sharesync.hpp"
#include "asynchash.hpp"
#include "idgen.hpp"
#include "weakfileinfo.hpp"
#include "queryhashtable.hpp"
#include "kwcache.hpp"

namespace Share {

class Cache;

class Manager
{
public:
	enum Task {NOTASK, SYNC, HASH, RESCAN};

	Manager();
	~Manager();

	void Start();
	WeakFileInfo Add(const FileInfo& info);
	WeakFileInfo Add(const std::string& path);
	void update(const FileInfo&);
	void Update(FileInfoPtr);
	void Recache(FileInfoPtr);
	void Remove(ID);
	void Remove(const std::string& path);
	void Shutdown();
	void OnTimer(std::time_t now);
	void RequestSync() { nextTask_ = SYNC; }
	WeakFileInfo GetByHashes(const Hashes::SHA1&, const Hashes::TTR&, const Hashes::ED2K&, const Hashes::MD5&);
	WeakFileInfo GetByUrn( const std::string& );
	void Rename(const std::string&, const std::string&);
	void hit(WeakFileInfo);
	void requested(WeakFileInfo);

	const QueryHashTable& Qht() const { return qht_; }
	std::time_t QhtTime() const { return qhtTime_; }

	template <typename Tag, typename Key>
	WeakFileInfo Get(Key key)
	{
		return WeakFileInfo(cache_.Get<Tag>(key));
	}

	template <class T>
	void FindByDn(const std::string& dn, T out)
	{
		const std::size_t max = 30;
		std::vector<FileInfoPtr> results;
		kwcache_.Find(dn, std::back_inserter(results));
		for(std::size_t i = 0; i < results.size() && i < max; ++i)
			*out++ = WeakFileInfo(results[i]);
	}

	template <class T>
	void Dump(T out) 
	{
		for(Cache::iterator i = cache_.begin(); i != cache_.end(); ++i)
			*out++ = WeakFileInfo(i->pInfo);
	}

private:
	void Add(FileInfoPtr);
	void Remove(FileInfoPtr);
	bool Load();
	bool Save();
	void Sync();
	void OnPathsSynced(const Sync::Result& result);
	void HashSomething();
	void OnHashed(const async_hash::Result&);
	void UpdateQHT(FileInfoPtr);
	FileInfoPtr lock(WeakFileInfo);

	template <typename T>
	bool ValidateHashUpdate(const T& h1, const T& h2)
	{
		if(h1 != h2)
		{
			if(h1.Empty()) return true;
			else throw NotPermited("Hash is already set");
		}
		return false;
	}

	//SubscribersContainer subscribers_;
	Cache cache_;
	KeywordCache<FileInfoPtr> kwcache_;
	Time::Period periodSync_;
	async_task::Work work_;
	Misc::IDGenerator idgen_;
	QueryHashTable qht_;
	QueryHashTable activeQht_;
	std::time_t qhtTime_;
	Time::Period periodSave_;
	Task nextTask_;
};

} //namespace Share
#endif //SHAREMANAGER_HPP

