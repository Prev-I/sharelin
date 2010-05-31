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

#ifndef IP_HPP
#define IP_HPP 

#include <string>
#include "types.hpp"

namespace IP
{

namespace Protocol
{
	enum Type {ANY, TCP, UDP};
}

struct Address
{
	Address(): value(0) {} 
	Address(uint32 v): value(v) {};
	bool Empty() const { return value == 0; }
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
	Endpoint(Address ii): ip(ii), port(0) {}
	Endpoint(Address ii, uint16 pp): ip(ii), port(pp) {}

	bool Empty() const { return ip.Empty(); }
	bool FromString(const std::string& s);
	std::string ToString() const;

	Address ip;
	uint16 port;
};	
	
bool operator< (const Address& ip1, const Address& ip2);
bool operator< (const Endpoint& ep1, const Endpoint& ep2);

bool operator== (const Address& ip1, const Address& ip2);
bool operator!= (const Address& ip1, const Address& ip2);

bool operator== (const Endpoint& ep1, const Endpoint& ep2);
bool operator!= (const Endpoint& ep1, const Endpoint& ep2);

} //namespace Net

template< typename Elem, typename Traits>
std::basic_ostream < Elem, Traits >& operator<<( std::basic_ostream< Elem, Traits >& os, const IP::Address& addr )
{
	os << addr.ToString();
	return os;
}

template< typename Elem, typename Traits>
std::basic_ostream < Elem, Traits >& operator<<( std::basic_ostream< Elem, Traits >& os, const IP::Endpoint& ep )
{
	os << ep.ToString();
	return os;
}

#endif //NETADDR_HPP


