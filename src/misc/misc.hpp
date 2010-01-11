/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Sharelin Project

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

#ifndef MISC_HPP
#define MISC_HPP

#include "types.hpp"
#include <string>
#include <ctime>

std::string IpToString(IPv4 ip);
IPv4 StringToIp(std::string str);

std::string EndpointToString(EndpointV4 p);
EndpointV4 StringToEndpoint(std::string str);

GUID GenerateGuid();

std::time_t Since(std::time_t t);

#endif //MISC_HPP
