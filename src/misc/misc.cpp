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
#include "misc.hpp"
#include <sstream>
#include <stdexcept>
#include <cstdlib>

std::time_t Since(std::time_t t)
{
	return time(0) - t;
}

GUID GenerateGuid()
{
	GUID guid;
	for(int i = 0; i < 16; ++i)
		guid.bytes[i] = std::rand() % 256;
	return guid;
}

std::string IpToString(IPv4 ip)
{
	unsigned char* i = (unsigned char*) &ip;
	std::stringstream s;
	s << int(i[3]) << "." << int(i[2]) << "." << int(i[1]) << "." << int(i[0]);
	return s.str();
}

IPv4 StringToIp(std::string str)
{
	for(std::size_t i = 0; i < str.size(); ++i)
		if(str[i] == '.') str[i] = ' ';
	std::stringstream s(str);
	uint a, b, c, d;
	IPv4 ip = INVALID_IP;
	if((s >> a >> b >> c >> d) && a <= 255 && b <= 255 && c <= 255 && d <= 255)
		ip = (a << 24) | (b << 16) | (c << 8) | d; 
	return ip;
}

std::string EndpointToString(EndpointV4 p)
{
	std::stringstream s;
	s << IpToString(p.ip) << ":" << p.port;
	return s.str();
}

EndpointV4 StringToEndpoint(std::string str)
{
	EndpointV4 result;
	std::string::size_type i = str.find(':');
	if(i != std::string::npos)
	{
		str[i] = ' ';
		std::stringstream s(str);	
		std::string strIp;
		if(s >> strIp >> result.port)
			result.ip = StringToIp(strIp);
	}
	return result;
}

 	
