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

#ifndef SHAREMANAGER_H
#define SHAREMANAGER_H
#include <string>
#include <set>
#include "queryhashtable.h"
#include "thread.h"
#include "searchmanager.h"
#include "sharedcache.h"
#include "types.h"

class G2Node;
class Hasher;

class ShareManager {
	friend class Hasher;
	SharedCache* p_cache;
	//Tree<std::string>* p_files_tree;
	
	//Sharelin* p_sharelin;
	Hasher* p_hasher;
	QueryHashTable hash_table;
	mutable Mutex mx_cache;
	Mutex mx_qht;
	LibStatus status;
	time_t time_save;
	typedef std::pair <std::string, uint32> FileRequest;
	std::set <FileRequest> unique_requests;
	bool qht_changed;
	time_t time_qht;

	bool UrnSearch(const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::MD5& md5, const Hashes::ED2K& ed2k, SharedFile& fi);
	void Updated();

public:
	template <typename T> bool RequestFile(const T& hash, SharedFile& fi, uint32 ip)
	{
		MLock lock(mx_cache);
	
		if(!hash.Empty() && p_cache->FindByHash(hash, fi) ) {
			std::pair< std::set<FileRequest>::iterator, bool > i;
			i = unique_requests.insert(FileRequest(fi.name, ip));
			if(i.second) p_cache->IncreaseRequests( fi.name );
			return true;
		}
	
		return false;
	}
	bool GetByHash(const Hashes::SHA1& hash, SharedFile& fi) const; //for uploaders
	bool GetByHash(const Hashes::MD5& hash, SharedFile& fi) const; //for uploaders
	bool GetByHash(const Hashes::TTR& hash, SharedFile& fi) const; //for uploaders
	bool GetByHash(const Hashes::BP& hash, SharedFile& fi) const; //for uploaders
	bool GetByHash(const Hashes::ED2K& hash, SharedFile& fi) const; //for uploaders
	void Start();
	ShareManager();
	void OnSearch(const G2Packet& packet, RequestSender* p_sender);
	
	LibStatus Status();
	void UpdateQHT(G2Node* p_node = 0);
	void Tic();
	
	UserShare GetUserShare();

	
};
QueryHit MakeHit(const SharedFile& fi, byte interest);

#endif //SHAREMANAGER_H
