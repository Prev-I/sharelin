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

#ifndef ASYNCWORK_HPP
#define ASYNCWORK_HPP

#include <stdexcept>

#include <boost/thread.hpp>
#include <boost/noncopyable.hpp>

#include "io.hpp"

class AsyncWork: public boost::noncopyable
{
public:
	struct BusyException: public std::logic_error
	{
		BusyException(): std::logic_error("I'm busy") {}
	};

	AsyncWork(ba::io_service&);
	virtual ~AsyncWork() {}

	virtual void stop();
	virtual bool active() const;

protected:
	virtual void run();
	virtual void work() = 0;
	virtual void done() = 0;
	bool stopped() const;
	bool safeStopped();
	void test() const;

	mutable boost::mutex mutex_;

private:
	void workWrap();
	void doneWrap();

	ba::io_service& io_;
	boost::thread thread_;
	bool active_;
};

#endif //ASYNCWORK_HPP

