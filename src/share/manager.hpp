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

#ifndef SHARE_MANAGER_HPP
#define SHARE_MANAGER_HPP

#include <map>
#include <set>
#include <stdexcept>
#include <list>
#include <ctime>

#include "types.hpp"
#include "cache.hpp"
#include "period.hpp"
#include "../asynctask.hpp"
#include "../sharesync.hpp"
#include "../asynchash.hpp"
#include "idgen.hpp"
#include "weakinfo.hpp"
#include "queryhashtable.hpp"
#include "kwcache.hpp"
#include "../querylang.hpp"

namespace share {

class Manager
{
public:
	enum Task {NOTASK, SYNC, HASH, RESCAN};

	struct NotPermited: public std::runtime_error
	{
		NotPermited(const std::string& msg): std::runtime_error(msg) {}
	};

	typedef Cache::NotFound NotFound;
	typedef Cache::AlreadyShared AlreadyShared;

	Manager();
	~Manager();

	void start();
	WeakInfo Add(const FileInfo& info);
	WeakInfo Add(const std::string& path);
	void update(const FileInfo&);
	void Update(InfoPtr);
	void Recache(InfoPtr);
	void Remove(ID);
	void Remove(const std::string& path);
	void shutdown();
	void tick();
	void RequestSync() { nextTask_ = SYNC; }
	WeakInfo GetByHashes(const Hashes::SHA1&, const Hashes::TTR&, const Hashes::ED2K&, const Hashes::MD5&);
	WeakInfo GetByUrn( const std::string& );
	void Rename(const std::string&, const std::string&);
	void hit(WeakInfo);
	void requested(WeakInfo);

	const QueryHashTable& Qht() const { return qht_; }
	std::time_t QhtTime() const { return qhtTime_; }

	WeakInfo find(const std::string& path) 	{ return find<tagPath>(path); }
	WeakInfo find(ID id) 			{ return find<tagId>(id); }
	WeakInfo find(const Hashes::SHA1& h) 	{ return find<tagSha1>(h); }
	WeakInfo find(const Hashes::TTR& h) 	{ return find<tagTtr>(h); }
	WeakInfo find(const Hashes::MD5& h) 	{ return find<tagMd5>(h); }
	WeakInfo find(const Hashes::ED2K& h) 	{ return find<tagEd2k>(h); }

	template <class T>
	void FindByDn(const std::string& dn, T out)
	{
		std::set<std::string> include;
		std::set<std::string> exclude;
		G2::KeywordsFromQuery(dn, std::inserter(include, include.begin()), std::inserter(exclude, exclude.begin()));

		const std::size_t max = 30;
		std::vector<InfoPtr> results;
		kwcache_.Find(include.begin(), include.end(), exclude.begin(), exclude.end(), std::back_inserter(results));
		for(std::size_t i = 0; i < results.size() && i < max; ++i)
			*out++ = WeakInfo(results[i]);
	}

	template <class T>
	void Dump(T out) 
	{
		std::vector<WeakInfo> v;
		cache_.dump(std::back_inserter(v));
		std::copy(v.begin(), v.end(), out);
	}

private:
	typedef Cache::tagPath tagPath;
	typedef Cache::tagId tagId;
	typedef Cache::tagSha1 tagSha1;
	typedef Cache::tagTtr tagTtr;
	typedef Cache::tagEd2k tagEd2k;
	typedef Cache::tagMd5 tagMd5;

	template <typename Tag, typename Key>
	WeakInfo find(Key key)
	{
		try { return WeakInfo(cache_.get<Tag>(key)); }
		catch(std::exception&) {}
		return WeakInfo();
	}
	
	void Add(InfoPtr);
	void Remove(InfoPtr);
	bool Load();
	bool Save();
	void Sync();
	void OnPathsSynced(const ShareSync::Result& result);
	void HashSomething();
	void OnHashed(const async_hash::Result&);
	void UpdateQHT(InfoPtr);
	InfoPtr lock(WeakInfo);

	/*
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
	*/

	//SubscribersContainer subscribers_;
	Cache cache_;
	KeywordCache<InfoPtr> kwcache_;
	util::Period periodSync_;
	async_task::Work work_;
	Misc::IDGenerator idgen_;
	QueryHashTable qht_;
	QueryHashTable activeQht_;
	std::time_t qhtTime_;
	util::Period periodSave_;
	Task nextTask_;
};

} //namespace share

#endif //SHARE_MANAGER_HPP

