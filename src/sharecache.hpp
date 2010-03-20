/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2010 by Andrew Stroganov <wieldar@gmail.com>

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

#ifndef SHARECACHE_HPP
#define SHARECACHE_HPP

#include <boost/multi_index_container.hpp>
#include <boost/multi_index/member.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include <string>
#include "hashes.hpp"
#include <set>
#include <list>
#include <map>
#include <vector>
#include "types.hpp"
#include "sharefileinfo.hpp"
#include "misc/idgen.hpp"

namespace Share
{

using boost::multi_index_container;
using namespace boost::multi_index;

class QueryHashTable;

namespace Tag 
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
	FileInfo, indexed_by<
		ordered_unique<
			tag<Tag::name>, BOOST_MULTI_INDEX_MEMBER(FileInfo, std::string, name)>,
		ordered_unique<
			tag<Tag::id>, BOOST_MULTI_INDEX_MEMBER(FileInfo, ID, id)>,
		ordered_non_unique<
			tag<Tag::hashed>, BOOST_MULTI_INDEX_MEMBER(FileInfo, time_t, hashed)>,
		ordered_non_unique<
			tag<Tag::sha1>, BOOST_MULTI_INDEX_MEMBER(FileInfo, Hashes::SHA1, sha1)>,
		ordered_non_unique<
			tag<Tag::md5>, BOOST_MULTI_INDEX_MEMBER(FileInfo, Hashes::MD5, md5)>,
		ordered_non_unique<
			tag<Tag::ed2k>, BOOST_MULTI_INDEX_MEMBER(FileInfo, Hashes::ED2K, ed2k)>,
		ordered_non_unique<
			tag<Tag::ttr>, BOOST_MULTI_INDEX_MEMBER(FileInfo, Hashes::TTR, ttr)>,
		ordered_non_unique<
			tag<Tag::bp>, BOOST_MULTI_INDEX_MEMBER(FileInfo, Hashes::BP, bp)> >
> FilesSet;

typedef FilesSet::index_iterator<Tag::id>::type CachedIterator;


class Cache 
{
public:
	Cache();
	void GetByDn(const std::string& dn, std::vector <FileInfo>& results);
	void Load();
	void Save();
	bool GetToHash(FileInfo& sfile);
	void Add(FileInfo& fi);
	void Add(const std::string& file_name);
	bool Update(const FileInfo& f);
	void Status(uint32 files, uint32 size) const;
	void BuildQueryHash(QueryHashTable& qh);
	void Remove(const std::string& name);
	void Remove(ID id);
	
	template <class C, typename T>
	bool Get(const T& var, FileInfo& fi) const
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
	
	template <typename Iterator, typename Functor>
	void Dump(Iterator iter, Functor f)
	{
		std::transform(cache.begin(), cache.end(), iter, f);
	}

private:
	typedef std::set<CachedIterator> IterSet;
	typedef std::map <std::string, IterSet> KeywordsMap;
	
	
	KeywordsMap map_keywords;
	uint32 kb_size;
	int files_count;
	FilesSet cache;
	
	void ApplyKeyword(std::list<CachedIterator>& lst, const std::string& kw, bool include);
	Misc::IDGenerator idGen_;
	
};

} //namespace Share

bool operator< (const Share::CachedIterator& it1, const Share::CachedIterator& it2) 
{ 
	return it1->id < it2->id; 
}

#endif //SHARECACHE_HPP
