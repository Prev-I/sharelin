/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov <savthe@gmail.com>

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

#ifndef DIRECTORYWALK_HPP
#define DIRECTORYWALK_HPP

#include <vector>
#include <string>
#include <boost/function.hpp>

#include "io.hpp"
#include "asyncwork.hpp"

class DirectoryWalk: public AsyncWork
{
public:
	typedef boost::function <void ()> Handler;
	typedef boost::function <bool (const std::string&)> Predicate;

	DirectoryWalk(ba::io_service&);

	template <typename T>
	void run(T begin, T end, Handler h, Predicate pred)
	{
		test();

		folders_.assign(begin, end);
		items_.clear();
		handler_ = h;
		predicate_ = pred;
		AsyncWork::run();
	}

	template <typename T>
	void getItems(T begin)
	{
		test();
		std::copy(items_.begin(), items_.end(), begin);
	}

private:
	void work();
	void done() { handler_(); }

	Predicate predicate_;
	std::vector <std::string> folders_;
	std::vector <std::string> items_;
	Handler handler_;
};

#endif //DIRECTORYWALK_HPP

