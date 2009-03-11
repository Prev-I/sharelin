/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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

#include <arpa/inet.h>
#include "g2node.h"
#include "types.h"
#include <stdlib.h>

HubInfo::HubInfo()
{
	p_gate = 0;
	timestamp = 0;
	qkey = 0;
	qtime = 0;
	try_after = 0;
	ordered = 0;
}

address4::address4(char* s, uint16 p)
{
	ip = inet_addr(s);
	port = p;
}

address4::address4(const std::string& s)
{
	ip = inet_addr(s.substr(0, s.find(":")).c_str());
	port = atoi(s.substr(s.find(":") + 1).c_str());
/*	char sip[16];
	for(i = 0; i < 16 && i < strlen(s) && s[i] != ':'; i++)
		sip[i] = s[i];
	sip[i] = 0;
	ip = inet_addr(sip);
	port = atoi(s + i + 1);*/
}

GUID::GUID(const byte* p)
{
	memcpy(bytes, p, 16);
}

bool operator== (const IPAddress& ip1, uint32 ip2)
{
}

bool operator==(const address4& addr1, const address4& addr2)
{
	return addr1.ip == addr2.ip && addr1.port == addr2.port;
}

bool operator<(const address4& addr1, const address4& addr2)
{
	if(addr1.ip == addr2.ip) return addr1.port < addr2.port;
	
	return addr1.ip < addr2.ip;
}

bool operator!=(const address4& addr1, const address4& addr2)
{
	return !(addr1==addr2);
}

bool operator< (const GUID& g1, const GUID& g2)
{
	return memcmp(g1.bytes, g2.bytes, 16) < 0;
}

bool operator== (const GUID& g1, const GUID& g2)
{
	return memcmp(g1.bytes, g2.bytes, 16) == 0;
}

bool operator!= (const GUID& g1, const GUID& g2)
{
	return !(g1 == g2);
}

