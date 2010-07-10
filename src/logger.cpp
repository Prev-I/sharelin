/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010 Andrey Stroganov <savthe@gmail.com>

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

#include "logger.hpp"
#include <string>
#include <ctime>

namespace {

template <typename T>
T& Timestamp(T& out)
{
	std::time_t rawtime;
  	struct tm * timeinfo;
  	char buffer [80];

  	time ( &rawtime );
  	timeinfo = localtime ( &rawtime );

  	strftime (buffer, 80, "[%H:%M:%S]", timeinfo);
	out << buffer;
	return out;
}

} //namespace 

Logger& operator<<(Logger& log, std::ostream& (*f)(std::ostream&))
{
	if(log.level_ <= log.verb_) f(std::cout);
	if(log.file_.is_open()) f(log.file_);

	return log;
}

Logger& Logger::Log(unsigned int level)
{
	level_ = level;

	file_ << level_ << " ";
	Timestamp(file_);
	if(level_ <= verb_) Timestamp(std::cout);

	*this << " ";

	return *this;
}

bool Logger::Open(const char* fname)
{
	file_.open(fname, std::fstream::out);
	return file_.good();
}

