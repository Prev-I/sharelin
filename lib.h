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

#ifndef LIB_H
#define LIB_H
#include <string>
#include <set>
#include "queryhashtable.h"
#include "thread.h"
#include "searchmanager.h"
#include "sharedcache.h"

class Lib;
class G2Node;

class LibItem{
public:
	int64 size;
	uint32 hashed_time;

	std::string path;
	HashSHA1 sha1;
	HashMD5 md5;
	HashTTR ttr;
	HashBP bp;
	HashED2K ed2k;
	std::string FullName() const;
	std::string Name() const;
	QueryHit Hit(byte ineterst = 0xff) const;
	
};

class Hasher: public Thread {
	int task;
	int delay;
	Lib* p_lib;
	uint32 finished;
	
	void Run(); //thread
	bool SyncFiles();
	bool HashCache();
	void UpdateLib();
	
	
public:
	enum task_t {FULL_SCAN, SYNC_FILES};
	
	enum speed_t {FAST = 0, NORMAL = 250, SLOW = 500};
	void Shutdown();
	Hasher(Lib* p);
	void Stop();
	void Start(int t);
	uint32 Finished();
};


class Lib {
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

protected:
	bool UrnSearch(const HashSet& urns, SharedFile& fi);
	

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
	bool GetByHash(const HashSHA1& hash, SharedFile& fi) const; //for uploaders
	bool GetByHash(const HashMD5& hash, SharedFile& fi) const; //for uploaders
	bool GetByHash(const HashTTR& hash, SharedFile& fi) const; //for uploaders
	bool GetByHash(const HashBP& hash, SharedFile& fi) const; //for uploaders
	bool GetByHash(const HashED2K& hash, SharedFile& fi) const; //for uploaders
	void Start();
	Lib();
	void OnSearch(const G2Packet& packet, RequestSender* p_sender);
	
	LibStatus Status();
	void UpdateQHT(G2Node* p_node = 0);
	void Tic();
	
	UserShare GetUserShare();

	
};
QueryHit MakeHit(const SharedFile& fi, byte interest);

#endif //LIB_H
