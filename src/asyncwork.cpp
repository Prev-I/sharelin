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

#include <boost/bind.hpp>

#include "asyncwork.hpp"

AsyncWork::AsyncWork(ba::io_service& io): 
	io_(io),
	active_(false)
{
}

void AsyncWork::workWrap()
{
	work();

	boost::mutex::scoped_lock lock(mutex_);
	if(active_)
		io_.post(boost::bind(&AsyncWork::doneWrap, this));
}

void AsyncWork::doneWrap()
{
	if(active_) 
	{
		active_ = false;
		done();
	}
}

void AsyncWork::run()
{
	test();
	active_ = true;
	thread_ = boost::thread(boost::bind(&AsyncWork::workWrap, this));
}

bool AsyncWork::safeStopped()
{
	boost::mutex::scoped_lock lock(mutex_);
	return !active_;
}

bool AsyncWork::stopped() const
{
	return !active_;
}

void AsyncWork::test() const
{
	boost::mutex::scoped_lock lock(mutex_);
	if(active_) throw BusyException();
}

bool AsyncWork::active() const
{
	boost::mutex::scoped_lock lock(mutex_);
	return active_;
}

void AsyncWork::stop()
{
	{
		boost::mutex::scoped_lock lock(mutex_);
		active_ = false;
	}

	thread_.join();
}

