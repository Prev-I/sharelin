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
#include <iostream>
#include "verbose.h"
#include "types.h"
#include "debug.h"

const uint MAX_LINES = 550;

Verbose::History Verbose::GetHistory()
{
	MLock lock(mx);
	return history;
}

std::string Timestamp(){
	time_t rawtime;
  	struct tm * timeinfo;
  	char buffer [80];

  	time ( &rawtime );
  	timeinfo = localtime ( &rawtime );

  	strftime (buffer, 80, "[%H:%M:%S] ", timeinfo);
	return std::string(buffer);
  	//std::cout << buffer ;
}

bool Verbose::Open(const std::string& fname)
{
	fout.open(fname.c_str(), std::ios::out);
	return fout.good();
}

void Verbose::OnData(const std::string& data, int lev) 
{
	MLock lock(mx);
	if(fout.good()) fout << Timestamp() << data << std::endl << std::flush;
	if(lev <= level) std::cout << Timestamp() << data << std::endl << std::flush;
	
	history.push_front(std::pair<int, std::string>(lev, Timestamp() + data));
	
	if(history.size() > MAX_LINES) history.pop_back();
}

Verbose::Verbose(const std::string& fname): level(1), bas(this, 1), adv(this, 2), dev(this, 3), all(this, 4), fix(this, 1, "FIXME") 
{
	Open(fname);
}

VerboseLevel& VerboseLevel::operator<<(const VerboseFlush& f)
{
	MLock lock(mx);
	p_verbose->OnData(prefix + buffer, level);
	buffer.clear();
	return *this;
}
