/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov <gtsy@mail.ru>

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

#ifndef NETADDR_HPP
#define NETADDR_HPP 

#include <string>
#include "types.hpp"

namespace Net
{

namespace Protocol
{
	enum Type {ANY, TCP, UDP};
}

struct IpAddress
{
	IpAddress(): value(0) {} 
	IpAddress(uint32 v): value(v) {};
	bool Empty() const { return value; }
	void Clear() { value = 0; }

	bool FromString(const std::string& s);
	std::string ToString() const;
	uint32 Reversed() const;
	void Reverse();

	uint32 value;
};

struct Endpoint
{
	Endpoint(): port(0) {}
	Endpoint(IpAddress ii, uint16 pp): ip(ii), port(pp) {}

	bool FromString(const std::string& s);
	std::string ToString() const;

	IpAddress ip;
	uint16 port;
};	
	
bool operator< (const IpAddress& ip1, const IpAddress& ip2);
bool operator< (const Endpoint& ep1, const Endpoint& ep2);

bool operator== (const IpAddress& ip1, const IpAddress& ip2);
bool operator!= (const IpAddress& ip1, const IpAddress& ip2);

bool operator== (const Endpoint& ep1, const Endpoint& ep2);
bool operator!= (const Endpoint& ep1, const Endpoint& ep2);

} //namespace Net

#endif //NETADDR_HPP


