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

#include "netaddr.hpp"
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

	Endpoint Retrieve(IpAddress ip);
	void Add(Endpoint ep);
	Endpoint GetToQuery();
	void Clear();
	std::size_t CountHubs() const;

private:
	typedef std::map <IpAddress, Endpoint> Cache;
	typedef std::list <Endpoint> HubsType;

	Cache cache_;
	HubsType hubs_;
};
#endif //KEYGATHER_HPP

