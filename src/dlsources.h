/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov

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

#ifndef DLSOURCES_H
#define DLSOURCES_H

#include "g2types.h"
#include <string>
#include <map>
#include <vector>
#include "thread.h"

struct SourceHost
{
	typedef std::vector<address4> HubsType;

	SourceHost(): tryAfter(0), failures(0), connections(0), maxConnections(1) {}
	SourceHost(address4 addr, const GUID& g, const HubsType& h): 
		address(addr), guid(g), hubs(h), tryAfter(0), failures(0), connections(0), maxConnections(1) {}

	address4 address;
	std::string uri;
	GUID guid;
	HubsType hubs;
	time_t tryAfter;
	uint failures;
	uint connections;
	uint maxConnections;
};

class DownloadSources
{
public:
	enum HostStatus {GOOD, WAIT, BADHOST};

	void Add(const SourceHost& host);
	void OnDisconnected(address4 address, HostStatus status);
	void SetMaxConnections(address4 address, uint maxConnections);
	bool Suggest(SourceHost& host);
	SourceHost GetHost(address4 address);
	SourceHost GetHost(const GUID& guid);
	void AddConnection(address4 address);
	uint Size();

	template <typename It>
	void Dump(It i)
	{
		MLock lock(mx_);
		for(HostCache::iterator iHost = cache_.begin(); iHost != cache_.end(); ++iHost)
			*i = iHost->second;
	}

private:
/*	struct KeyAddress {};
	struct KeyTryAfter {};
	typedef multi_index_container<
		SourceHost, indexed_by<
			ordered_unique<
				tag<KeyAddress>, BOOST_MULTI_INDEX_MEMBER(SourceHost, address4, address)>,
			ordered_non_unique<
				tag<KeyTryAfter>, BOOST_MULTI_INDEX_MEMBER(SourcHost, time_t, tryAfter)> >
	> HostCache;
	typedef HostCache::index_iterator<KeyAddress>::type AddressIterator;
	typedef HostCache::index_iterator<KeyTryAfter>::type TryAfterIterator;
	*/
	typedef std::map<address4, SourceHost> HostCache;
	typedef std::map<address4, time_t> BannedHosts;
	typedef std::map<GUID, address4> GuidsTable;
	Mutex mx_;
	HostCache cache_;
	BannedHosts banned_;
	GuidsTable guids_;

};

#endif //DLSOURCES_H
