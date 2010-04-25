/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#ifndef KEYGATHER_HPP
#define KEYGATHER_HPP

#include "ip.hpp"
#include <stdexcept>
#include <map>
#include <list>

class KeyGather
{
public:
	class Error: public std::runtime_error
	{
		public: 
		Error(const std::string& err): std::runtime_error(err) {}
	};

	struct Hub
	{
		Hub() {}
		Hub(IP::Endpoint ep, IP::Endpoint rep): endpoint(ep), returnEndpoint(rep) {}
		IP::Endpoint endpoint;
		IP::Endpoint returnEndpoint;
	};

	Hub Retrieve(IP::Address ip);
	IP::Endpoint Front();
	void PopFront() { hubs_.pop_front(); }
	void Requested(IP::Endpoint endpoint, IP::Endpoint returnEndpoint);
	void Add(IP::Endpoint ep);
	void Clear();
	std::size_t CountHubs() const;

private:
	typedef std::map <IP::Address, Hub> Cache;
	typedef std::list <IP::Endpoint> HubsType;

	Cache cache_;
	HubsType hubs_;
};
#endif //KEYGATHER_HPP

