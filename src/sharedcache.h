/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008 Sharelin project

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

#ifndef SHAREDCACHE_H
#define SHAREDCACHE_H
#include <boost/multi_index_container.hpp>
#include <boost/multi_index/member.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include <string>
#include "hashes.h"
#include <set>
#include <list>
#include <map>
#include <vector>
#include "thread.h"
#include "types.h"
#include <vector>

using boost::multi_index_container;
using namespace boost::multi_index;

class QueryHashTable;

struct IncompleteFileInfo
{
	IncompleteFileInfo(): paused(false) {}
	std::set<std::string> known_names;
	std::string actual_name;
	bool paused;
};

struct DescriptiveFileInfo
{
	DescriptiveFileInfo(): size(0) {}
	std::string name; //name of file if !partial. If partial, the physical name is actual_name;
	Hashes::SHA1 sha1;
	Hashes::MD5 md5;
	Hashes::ED2K ed2k;
	Hashes::TTR ttr;
	Hashes::BP bp;
	int64 size;
	std::vector<std::string> sources; //can be used to advertize sources for downloaded files
};

struct SharedFile: public DescriptiveFileInfo, IncompleteFileInfo
{
	SharedFile() { Reset(); }
	SharedFile(const DescriptiveFileInfo& dfi): 
			DescriptiveFileInfo(dfi) { Reset(); }
	void Reset()
	{
		hashed = 0;
		hits = 0;
		requests = 0;
		id = 0;
		partial = false;
	}
	
	uint32 hashed;
	uint hits;
	uint requests;
	bool partial;
	ID id;
};

namespace shr
{
	struct name{};
	struct hashed{};
	struct sha1{};
	struct md5{};
	struct ed2k{};
	struct ttr{};
	struct bp{};
	struct id{};
}

typedef multi_index_container<
	SharedFile, indexed_by<
		ordered_unique<
			tag<shr::name>, BOOST_MULTI_INDEX_MEMBER(DescriptiveFileInfo, std::string, name)>,
		ordered_unique<
			tag<shr::id>, BOOST_MULTI_INDEX_MEMBER(SharedFile, ID, id)>,
		ordered_non_unique<
			tag<shr::hashed>, BOOST_MULTI_INDEX_MEMBER(SharedFile, uint32, hashed)>,
		ordered_non_unique<
			tag<shr::sha1>, BOOST_MULTI_INDEX_MEMBER(DescriptiveFileInfo, Hashes::SHA1, sha1)>,
		ordered_non_unique<
			tag<shr::md5>, BOOST_MULTI_INDEX_MEMBER(DescriptiveFileInfo, Hashes::MD5, md5)>,
		ordered_non_unique<
			tag<shr::ed2k>, BOOST_MULTI_INDEX_MEMBER(DescriptiveFileInfo, Hashes::ED2K, ed2k)>,
		ordered_non_unique<
			tag<shr::ttr>, BOOST_MULTI_INDEX_MEMBER(DescriptiveFileInfo, Hashes::TTR, ttr)>,
		ordered_non_unique<
			tag<shr::bp>, BOOST_MULTI_INDEX_MEMBER(DescriptiveFileInfo, Hashes::BP, bp)> >
> FilesSet;

		
class SharedCache 
{
	typedef FilesSet::index_iterator<shr::id>::type CachedIterator;
	typedef std::set<CachedIterator> IterSet;
	typedef std::map <std::string, IterSet> KeywordsMap;
	
	friend bool operator< (const CachedIterator& it1, const CachedIterator& it2);
	
	KeywordsMap map_keywords;
	Mutex mx_cache;
	uint32 kb_size;
	int files_count;
	FilesSet cache;
	
	void ApplyKeyword(std::list<CachedIterator>& lst, const std::string& kw, bool include);
	
public:
	SharedCache();
	void GetByDn(const std::string& dn, std::vector <SharedFile>& results);
	void Load();
	void Save();
	bool GetToHash(SharedFile& sfile);
	void GetNames(std::set<std::string>& names);
	void Add(SharedFile& fi);
	void Add(const std::string& file_name);
	bool Update(const SharedFile& f);
	void Status(uint32 files, uint32 size) const;
	void BuildQueryHash(QueryHashTable& qh);
	void Remove(const std::string& name);
	void Remove(ID id);
	
	template <class C, typename T>
	bool Get(const T& var, SharedFile& fi) const
	{
		typename FilesSet::index_iterator<C>::type i = cache.get<C>().find(var);
		if(i == get<C>(cache).end()) return false;
		fi = *i;
		return true;
	}
	
	template <class C, typename T>
	ID Find(const T& var) const
	{
		typename FilesSet::index_iterator<C>::type i = cache.get<C>().find(var);
		return i == get<C>(cache).end() ? INVALID_ID : i->id;
	}
	
	template <class C, typename T>
	void Dump(T res)
	{
		for(FilesSet::iterator i = cache.begin(); i != cache.end(); ++i, ++res)
			*res = C(*i);
	}
};

#endif //SHAREDCACHE_H
