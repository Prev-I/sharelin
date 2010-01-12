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

#include "netaddr.hpp"
#include <assert.h>
#include <sstream>
#include <iostream>

bool IpAddress::FromString(const std::string& sip)
{
	std::string tmpStr(sip);

	for(std::size_t i = 0; i < tmpStr.size(); ++i)
                if(tmpStr[i] == '.') tmpStr[i] = ' ';

	Clear();

        std::stringstream s(tmpStr);
        uint a, b, c, d;
        if((s >> a >> b >> c >> d) && a <= 255 && b <= 255 && c <= 255 && d <= 255)
	{
                value = (a << 24) | (b << 16) | (c << 8) | d; 
		return true;
	}

	return false;
}

std::string IpAddress::ToString() const
{
        std::stringstream s;
	s << (value >> 24) << "." << ((value & 0x00FF0000) >> 16) << "." << ((value & 0x0000FF00) >> 8) << "." << (value & 0x000000FF);
        return s.str();
}

bool Endpoint::FromString(const std::string& ep)
{
	std::string tmpStr(ep);
	std::string::size_type i = tmpStr.find(':');
        if(i != std::string::npos)
        {
                tmpStr[i] = ' ';
                std::stringstream s(tmpStr);       
                std::string strIp;
                if(s >> strIp >> port)
			return ip.FromString(strIp);
        }

        return false; 
}

std::string Endpoint::ToString() const
{
	std::stringstream s;
        s << ip.ToString() << ":" << port;
	return s.str();
}

bool operator< (const IpAddress& ip1, const IpAddress& ip2)
{
	return ip1.value < ip2.value;
}

bool operator< (const Endpoint& ep1, const Endpoint& ep2)
{
	return ep1.ip.value == ep2.ip.value ? ep1.port < ep2.port : ep1.ip.value < ep2.ip.value;
}

bool operator== (const IpAddress& ip1, const IpAddress& ip2)
{
	return ip1.value == ip2.value;
}

bool operator!= (const IpAddress& ip1, const IpAddress& ip2)
{
	return !(ip1 == ip2);
}

bool operator== (const Endpoint& ep1, const Endpoint& ep2)
{
	return ep1.ip == ep2.ip && ep1.port == ep2.port;
}

bool operator!= (const Endpoint& ep1, const Endpoint& ep2)
{
	return !(ep1 == ep2);
}

