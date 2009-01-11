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

#include <fstream>
#include "misc.h"
#include "verbose.h"
#include "thread.h"


void Verbose::SetLevel(int n){
	level = n;
}

Verbose::Verbose(int lev)
{
	level = lev;
	log.open("sharelin.log", std::ios::out);
	if(!log.good()) {
		std::cout << "Can't open sharelin.log" << std::endl;
	}
}

void Verbose::PrintAdv(const std::string& s)
{
	Print(s, ADV);
}
void Verbose::PrintDev(const std::string& s)
{
	Print(s, DEV);
}
/*void Verbose::GetHistory(std::vector& vec)
{
	MLock lock(mx);
}
*/
void Verbose::Print(std::string s, int n)
{
	MLock lock(mx);
	if(n <= level) {
		std::cout << GetTimestamp();
		std::cout << s << std::endl << std::flush;
//		history.push(GetTimestamp() + s);
//		if(history.size() == 300)
//			history.pop();
	}
	if(n <= 3) 
		if(log.good()) log << GetTimestamp() << s << std::endl;
}
std::string GetTimestamp(){
	time_t rawtime;
  	struct tm * timeinfo;
  	char buffer [80];

  	time ( &rawtime );
  	timeinfo = localtime ( &rawtime );

  	strftime (buffer,80,"[%H:%M:%S] ",timeinfo);
	return std::string(buffer);
  	//std::cout << buffer ;
}

void Verbose::Fixme(std::string s, std::string f){
	if(f == "")
		std::cout << "FIXME: " << s << std::endl << std::flush;
	else
		std::cout << "FIXME: " << f << "(): " << s << std::endl << std::flush;
	if(log.good()) log << "FIXME: " << s << " " << f << std::endl;
	
}
