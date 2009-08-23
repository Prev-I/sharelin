/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Andrey Stroganov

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

#ifndef DNSRESOLVER_H
#define DNSRESOLVER_H

#include "thread.h"
#include "types.h"
#include <string>
#include <map>
#include <set>

const uint32 INVALID_IP = 0;

class DnsResolver: public Thread
{
public:
	typedef std::pair <bool, uint32> Result;
	Result Resolve(const std::string& name);

private:
	typedef std::map <std::string, uint32> NameIpTable;
	typedef std::set<std::string> NameQueue;

	NameIpTable resolvedNames_;
	NameQueue pendingNames_;
	Mutex mx_;
	void Run();
};

#endif //DNSRESOLVER_H
