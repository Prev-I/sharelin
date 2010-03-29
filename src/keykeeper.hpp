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

#ifndef KEYKEEPER_HPP
#define KEYKEEPER_HPP

#include <list>
#include <set>
#include "net.hpp"
#include "types.hpp"
#include <stdexcept>
#include "g2commons.hpp"

class KeyKeeper
{
public:
	class Error: public std::runtime_error
	{
		public:
		Error(const std::string& err): std::runtime_error(err) {}
	};

	std::size_t Size() const;
	bool Has(Net::IpAddress ip) const;
	void Move();
	void Remove(Net::IpAddress ip);
	void AddKey(Net::Endpoint endpoint, Net::Endpoint returnEndpoint, uint32 key);
	HubWithKey& Top();
	
private:
	typedef std::set<Net::IpAddress> Cache;
	typedef std::list<HubWithKey> HubsType;

	Cache cache_;
	HubsType hubs_;
};

#endif //KEYKEEPER_HPP

