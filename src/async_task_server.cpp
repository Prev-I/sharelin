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

#include "foreach.hpp"
#include "async_task_server.hpp"
#include "verb.hpp"

AsyncTaskServer::AsyncTaskServer(boost::asio::io_service& io, std::size_t m):
	io_(io), max_threads_(m)
{
}

void AsyncTaskServer::attach(TaskPtr p)
{
	verb1::asy << "Attaching task: " << p->name() << std::endl;
	queue_.push_back(p);

	run_next_task();
}


void AsyncTaskServer::cancel_all()
{
	foreach(TaskPtr p, tasks_)
	{
		verb1::asy << "Stopping task: " << p->name() << std::endl;
		p->cancel();
	}

	tasks_.clear();
	queue_.clear();
}

void AsyncTaskServer::async_done(TaskPtr p)
{
	io_.post(bind(&AsyncTaskServer::done, this, p));
}

void AsyncTaskServer::done(TaskPtr p)
{
	verb1::asy << "Finished task: " << p->name() << std::endl;
	tasks_.erase(p);
	p->done();
	run_next_task();
}

void AsyncTaskServer::run_next_task()
{
	while(tasks_.size() < max_threads_ && !queue_.empty())
	{
		TaskPtr p = queue_.front();
		queue_.pop_front();
		if(p->cancelled()) 
		{
			verb1::asy << "Skipping cancelled task: " << p->name() << std::endl;
			continue;
		}

		verb1::asy << "Starting task: " << p->name() << std::endl;
		tasks_.insert(p);
		p->run(bind(&AsyncTaskServer::async_done, this, p));
	}
}

