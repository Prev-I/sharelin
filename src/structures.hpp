/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010 Andrey Stroganov <savthe@gmail.com>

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

#ifndef G2COMMONS_HPP
#define G2COMMONS_HPP

#include "types.hpp"
#include "ip.hpp"
#include "media.hpp"
#include <string>
#include <set>
#include <vector>
#include "hashes.hpp"
#include <boost/shared_ptr.hpp>
#include "guid.hpp"

namespace G2 {
	class Packet;
}

class FileMap;
typedef boost::shared_ptr<FileMap> FileMapPtr;

void ExtractUrn(const G2::Packet& urn, Hashes::SHA1& sha1, Hashes::TTR& ttr, Hashes::MD5& md5, Hashes::ED2K& ed2k);

struct HubInfo 
{
	HubInfo(): timestamp(0) {};
	uint32 timestamp;
	IP::Endpoint endpoint;
};

struct HubWithKey
{
	HubWithKey(): key(0), searchedTime(0), keyTime(0) {}
	IP::Endpoint endpoint;
	IP::Endpoint returnEndpoint;
	uint32 key;
	std::time_t searchedTime;
	std::time_t keyTime;
};

bool operator< (const HubWithKey& hub1, const HubWithKey& hub2);

struct NodeInfo
{
	IP::Endpoint endpoint;
	GUID guid;
	uint32 vendor;
};

struct SearchCriteria
{
	SearchCriteria(): mediaType(0), min(0), max(0), endless(false) {}
	std::string dn;
	Media::Type mediaType;
	uint64 min;
	uint64 max;
	Hashes::SHA1 sha1;
	Hashes::TTR ttr;
	Hashes::MD5 md5;
	Hashes::ED2K ed2k;
	std::set <std::string> extensions;
	bool endless;
};

struct QueryHit
{
	QueryHit(): available(false), partial(0), id(0), size(0), group(0){}

	bool available;
	uint32 partial;
	uint32 id;
	file_offset_t size;
	char group;
	Hashes::SHA1 sha1;
	Hashes::MD5 md5;
	Hashes::TTR ttr;
	Hashes::ED2K ed2k;
	std::string url;
	std::string dn;
	std::string meta;
	uint16 cachedSources;
	std::string comment;
};
	
struct SourceHost
{
	typedef std::vector<IP::Endpoint> HubsContainer;

	IP::Endpoint endpoint;
	std::string uri;
	GUID guid;
	HubsContainer hubs;
};

struct SourceHostEx: public SourceHost
{
	typedef boost::shared_ptr<SourceHostEx> Ptr;

	SourceHostEx(): tryAfter(0), failures(0), connections(0), maxConnections(1) {}
	SourceHostEx(const SourceHost& src): SourceHost(src), tryAfter(0), failures(0), connections(0), maxConnections(1) {}

	std::time_t tryAfter;
	uint failures;
	uint connections;
	uint maxConnections;
	uint32 vendor;
	std::string nick;
};

struct SearchResult
{
	QueryHit hit;
	SourceHost source;
	uint id;
};

typedef std::vector<SourceHost> SourceHostsContainer;
typedef boost::shared_ptr<SourceHost> SourceHostPtr;

struct DownloadRequest
{
	Hashes::SHA1 sha1;
	Hashes::TTR ttr;
	Hashes::MD5 md5;
	Hashes::ED2K ed2k;
	file_offset_t size;
	std::string name;
};
	

#endif //G2COMMONS_HPP

