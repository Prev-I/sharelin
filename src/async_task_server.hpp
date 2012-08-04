/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2012  Andrey Stroganov <savthe@gmail.com>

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

#ifndef ASYNC_TASK_SERVER_HPP
#define ASYNC_TASK_SERVER_HPP

#include <list>
#include <set>

#include <boost/asio/io_service.hpp>

#include "async_task/task.hpp"

class AsyncTaskServer
{
	typedef async_task::TaskPtr TaskPtr;

public:
	AsyncTaskServer(boost::asio::io_service& io, std::size_t m = 5);

	void attach(TaskPtr);
	void detach(TaskPtr);
	void cancel_all();

private:
	void async_done(TaskPtr);
	void done(TaskPtr);
	void run_next_task();
	void remove(TaskPtr);

	typedef std::list<TaskPtr> Queue;
	typedef std::set<TaskPtr> Tasks;

	boost::asio::io_service& io_;
	std::size_t max_threads_;
	Tasks tasks_;
	Queue queue_;	
};


#endif // ASYNC_TASK_SERVER_HPP

