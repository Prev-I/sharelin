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

#ifndef G2NODEINFO_HPP
#define G2NODEINFO_HPP

#include "ip.hpp"
#include "guid.hpp"
#include "types.hpp"
#include <ctime>

namespace G2 {

struct HubInfo 
{
	HubInfo(): timestamp(0) {};
	uint32 timestamp;
	ip::Endpoint endpoint;
};

struct SearchableHub
{
	SearchableHub(): key(0), searchedTime(0), keyTime(0) {}
	ip::Endpoint endpoint;
	ip::Endpoint returnEndpoint;
	uint32 key;
	std::time_t searchedTime;
	std::time_t keyTime;
};

struct NodeInfo
{
	ip::Endpoint endpoint;
	GUID guid;
	uint32 vendor;
};

bool operator< (const SearchableHub& hub1, const SearchableHub& hub2);

} //namespace G2

#endif //G2NODEINFO_HPP
