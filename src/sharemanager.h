/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Sharelin project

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
#include "g2types.h"
#include "sharedfile.h"
#include "sharedcache.h"

class G2Node;
class SMThread;
class SharedCache;

class ShareManager 
{
	friend class SMThread;
	
	typedef std::pair <std::string, uint32> FileRequest;
	
	SharedCache* p_cache;
	SMThread* p_smthread;
	QueryHashTable hash_table;
	mutable Mutex mx_cache;
	Mutex mx_qht;
	LibStatus status;
	time_t time_save;
	std::set <FileRequest> unique_requests;
	time_t time_qht_;
	bool cache_changed_;

	bool UrnSearch(const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::MD5& md5, const Hashes::ED2K& ed2k, SharedFile& fi);
	void Updated();
	void OnCacheChanged();

public:
	ShareManager();
	void Start();
	void OnSearch(const G2Packet& packet, RequestSender* p_sender);
	LibStatus Status();
	void UpdateQHT(G2Node* p_node = 0);
	void Tic();
	void RegisterUpload(const std::string& name, IP ip);
	void Add(SharedFile& f);
	void Update(const SharedFile& f);
	void Remove(ID id);
	void Save();
	
	template <class C, typename T >
	bool Get(const T& val, SharedFile& f) const
	{
		MLock lock(mx_cache);
		return p_cache->Get<C>(val, f);
	}
	
	template <class C, typename T >
	ID Find(const T& val) const
	{
		MLock lock(mx_cache);
		return p_cache->Find<C>(val);
	}
	
	template <typename Iterator, typename Functor>
	void Dump(Iterator iter, Functor f)
	{
		MLock lock(mx_cache);
		p_cache->Dump(iter, f);
	}
	
};

#endif //SHAREMANAGER_H
