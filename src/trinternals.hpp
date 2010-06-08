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

#ifndef TRINTERNALS_HPP
#define TRINTERNALS_HPP

#include <list>
#include <vector>
#include <stdexcept>
#include <queue>
#include "g2packet.hpp"
#include <string>
#include "ip.hpp"
#include <iostream>
#include <map>
#include "bytepool.hpp"


namespace Udp
{


typedef std::vector <char> Payload;
typedef std::vector <char> RawPacket;
typedef uint16 PacketID;

class PacketError: public std::runtime_error
{
public:
	PacketError(const std::string& msg): std::runtime_error(msg) {}
};




} //udp

#endif //TRINTERNALS_HPP
