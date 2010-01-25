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

#ifndef G2TYPES_HPP
#define G2TYPES_HPP

#include "types.hpp"
#include "net.hpp"
#include "media.hpp"
#include <string>
#include <set>

struct HubInfo 
{
	HubInfo(): timestamp(0) {};
	uint32 timestamp;
	Net::Endpoint endpoint;
};

struct HubWithKey
{
	HubWithKey(): key(0), timestamp(0), query(0) {}
	Net::Endpoint endpoint;
	Net::Endpoint returnEndpoint;
	uint32 key;
	std::time_t timestamp;
	std::time_t query;
};

struct NodeInfo
{
	Net::Endpoint endpoint;
	GUID guid;
	uint32 vendor;
};

struct SearchCriteria
{
	SearchCriteria(): mediaType(0), min(0), max(0) {}
	std::string dn;
	Media::Type mediaType;
	uint64 min;
	uint64 max;
	std::set <std::string> extensions;
};

#endif //G2TYPES_HPP

