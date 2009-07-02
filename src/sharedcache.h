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

using boost::multi_index_container;
using namespace boost::multi_index;

class QueryHashTable;

struct SharedFile {
	SharedFile(): size(0), hashed(0), hits(0), requests(0) {}
	std::string name;
	int64 size;
	uint32 hashed;
	uint hits;
	uint requests;
	Hashes::SHA1 sha1;
	Hashes::MD5 md5;
	Hashes::ED2K ed2k;
	Hashes::TTR ttr;
	Hashes::BP bp;
	std::string RelativeName() const;
};

namespace shr
{
	struct id{};
	struct name{};
	struct hashed{};
	struct sha1{};
	struct md5{};
	struct ed2k{};
	struct ttr{};
	struct bp{};
	struct size{};
	struct hits{};
	struct requests{};
}

typedef multi_index_container<
	SharedFile, indexed_by<
		ordered_unique<
			tag<shr::name>, BOOST_MULTI_INDEX_MEMBER(SharedFile, std::string, name)>,
		ordered_non_unique<
			tag<shr::hashed>, BOOST_MULTI_INDEX_MEMBER(SharedFile, uint32, hashed)>,
		ordered_non_unique<
			tag<shr::sha1>, BOOST_MULTI_INDEX_MEMBER(SharedFile, Hashes::SHA1, sha1)>,
		ordered_non_unique<
			tag<shr::md5>, BOOST_MULTI_INDEX_MEMBER(SharedFile, Hashes::MD5, md5)>,
		ordered_non_unique<
			tag<shr::ed2k>, BOOST_MULTI_INDEX_MEMBER(SharedFile, Hashes::ED2K, ed2k)>,
		ordered_non_unique<
			tag<shr::ttr>, BOOST_MULTI_INDEX_MEMBER(SharedFile, Hashes::TTR, ttr)>,
		ordered_non_unique<
			tag<shr::bp>, BOOST_MULTI_INDEX_MEMBER(SharedFile, Hashes::BP, bp)> >
> FilesSet;

typedef multi_index_container<
	SharedFile, indexed_by<
		ordered_unique<
			tag<shr::name>, BOOST_MULTI_INDEX_MEMBER(SharedFile, std::string, name)>,
		ordered_non_unique<
			tag<shr::size>, BOOST_MULTI_INDEX_MEMBER(SharedFile, int64, size), std::greater<int64> >,
		ordered_non_unique<
			tag<shr::hits>, BOOST_MULTI_INDEX_MEMBER(SharedFile, uint, hits), std::greater<uint> >,
		ordered_non_unique<
			tag<shr::requests>, BOOST_MULTI_INDEX_MEMBER(SharedFile, uint, requests), std::greater<uint> >
	>
> UserShare;
		
class SharedCache {
	Mutex mx_cache;
	uint32 kb_size;
	int files_count;
	FilesSet cache;
	std::map <std::string, std::set<FilesSet::iterator> > map_keywords;
	
	void ApplyKeyword(std::list<FilesSet::iterator>& lst, const std::string& kw, bool include);
	
public:
	SharedCache();
	void FindByDn(const std::string& dn, std::vector <SharedFile>& results);
	void Load();
	void Save();
	bool GetToHash(SharedFile& sfile);
	void GetFileNames(std::set<std::string>& filenames);
	void Add(SharedFile fi);
	void Add(const std::string& file_name);
	bool Update(const SharedFile& f);
	int Count() const;
	uint32 Size() const; //KB
	int Files() const;
	void Show();
	void BuildQueryHash(QueryHashTable& qh);
	void RemoveByName(const std::string& name);
	void IncreaseHits(const std::string& name);
	void IncreaseRequests(const std::string& name);
	UserShare GetUserShare();
	
	template <class C, typename T >
	bool Find(const T& hash, SharedFile& fi) const
	{
		typename FilesSet::index_iterator<C>::type i = cache.get<C>().find(hash);
		if(i == get<C>(cache).end()) return false;
		fi = *i;
		return true;
	}
	
	
};

#endif //SHAREDCACHE_H
