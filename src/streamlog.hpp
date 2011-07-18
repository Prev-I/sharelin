/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011 Andrey Stroganov <savthe@gmail.com>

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

#ifndef STREAMLOG_HPP
#define STREAMLOG_HPP

#include <boost/noncopyable.hpp>

#include "logger.hpp"
#include <string>
#include <ostream>
#include <sstream>

template <int level>
class StreamLog: public boost::noncopyable
{
	std::string buffer_;

	template <int lev, typename T> friend StreamLog<lev>& operator<<(StreamLog<lev>&, const T&);
	template <int lev> friend StreamLog<lev>& operator<<(StreamLog<lev>& log, std::ostream& (*fn)(std::ostream&));
};

template <int level>
StreamLog<level>& operator<<(StreamLog<level>& log, std::ostream& (*f)(std::ostream&))
{
	Logger::Instance()->Log(level, log.buffer_);
	log.buffer_.clear();
	return log;
}

template <int level, typename T>
StreamLog<level>& operator<<(StreamLog<level>& log, const T& data)
{
	std::stringstream s;
	s << data;
	log.buffer_.append(s.str());
	return log;
}

#endif //STREAMLOG_HPP

