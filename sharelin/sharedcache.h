/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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
#include "types.h"
#include <string>
#include "hash.h"
#include <set>
#include <list>
#include <map>
#include <vector>
#include "thread.h"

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
	HashSHA1 sha1;
	HashMD5 md5;
	HashED2K ed2k;
	HashTTR ttr;
	HashBP bp;
	std::vector<byte> file_map;
	std::vector<byte> tiger_tree;
	ID id;
	
	std::string RelativeName() const;
};

struct key_id{};
struct key_name{};
struct key_hashed{};
struct key_sha1{};
struct key_md5{};
struct key_ed2k{};
struct key_ttr{};
struct key_bp{};
struct key_size{};
struct key_hits{};
struct key_requests{};

typedef multi_index_container<
	SharedFile, indexed_by<
		ordered_unique<
			tag<key_name>, BOOST_MULTI_INDEX_MEMBER(SharedFile, std::string, name)>,
		ordered_unique<
			tag<key_id>, BOOST_MULTI_INDEX_MEMBER(SharedFile, ID, id)>,
		ordered_non_unique<
			tag<key_hashed>, BOOST_MULTI_INDEX_MEMBER(SharedFile, uint32, hashed)>,
		ordered_non_unique<
			tag<key_sha1>, BOOST_MULTI_INDEX_MEMBER(SharedFile, HashSHA1, sha1)>,
		ordered_non_unique<
			tag<key_md5>, BOOST_MULTI_INDEX_MEMBER(SharedFile, HashMD5, md5)>,
		ordered_non_unique<
			tag<key_ed2k>, BOOST_MULTI_INDEX_MEMBER(SharedFile, HashED2K, ed2k)>,
		ordered_non_unique<
			tag<key_ttr>, BOOST_MULTI_INDEX_MEMBER(SharedFile, HashTTR, ttr)>,
		ordered_non_unique<
			tag<key_bp>, BOOST_MULTI_INDEX_MEMBER(SharedFile, HashBP, bp)> >
> files_set;

typedef multi_index_container<
	SharedFile, indexed_by<
		ordered_unique<
			tag<key_name>, BOOST_MULTI_INDEX_MEMBER(SharedFile, std::string, name)>,
		ordered_non_unique<
			tag<key_size>, BOOST_MULTI_INDEX_MEMBER(SharedFile, int64, size), std::greater<int64> >,
		ordered_non_unique<
			tag<key_hits>, BOOST_MULTI_INDEX_MEMBER(SharedFile, uint, hits), std::greater<uint> >,
		ordered_non_unique<
			tag<key_requests>, BOOST_MULTI_INDEX_MEMBER(SharedFile, uint, requests), std::greater<uint> >
	>
> UserShare;
		
class SharedCache {
	typedef files_set::index_iterator<key_id>::type id_iterator;
	id_iterator id_end();
	Mutex mx_cache;
	uint32 kb_size;
	int files_count;
	files_set cache;
	std::map <std::string, std::set<files_set::iterator> > map_keywords;
	void ApplyKeyword(std::list<files_set::iterator>& lst, const std::string& kw, bool include);
	id_iterator Find(ID id);
	ID GenID();
	
public:
	SharedCache();
	bool FindByHash( const HashSHA1& sha1, SharedFile& fi ) const;
	bool FindByHash( const HashMD5& md5, SharedFile& fi ) const;
	bool FindByHash( const HashED2K& ed2k, SharedFile& fi ) const;
	bool FindByHash( const HashTTR& ttr, SharedFile& fi ) const;
	bool FindByHash( const HashBP& bp, SharedFile& fi ) const;
	void Find(const std::string& dn, std::vector <SharedFile>& results);
	//void Update(ID id, const FileMap& fmap);
	//void Update(ID id, const TigerTree& tree);
	bool GetToHash(std::string& filename);
	std::string GetOutdated();
	void Update(const SharedFile& f);
	void Load();
	void GetFileNames(std::set<std::string>& filenames);
	void Add(SharedFile fi);
	void Add(const std::string& file_name, bool partial);
	int Count() const;
	uint32 Size() const; //KB
	int Files() const;
	void Show();
	void BuildQueryHash(QueryHashTable& qh);
	void Save();
	void RemoveByName(const std::string& name);
	void IncreaseHits(const std::string& name);
	void IncreaseRequests(const std::string& name);
	UserShare GetUserShare();
	
};

#endif //SHAREDCACHE_H
