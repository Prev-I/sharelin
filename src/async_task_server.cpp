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

#include <cassert>

#include "async_task_server.hpp"
#include "io.hpp"

using namespace async_task;

void AsyncTaskServer::Add(Task::Ptr p)
{
	tasks_.push_back(p);
	Update();
}

void AsyncTaskServer::Update()
{
	if(tasks_.empty()) return;
	if(threads_.size() == size_) return;

	assert(threads_.size() < size_);

	Task::Ptr p = tasks_.front();
	tasks_.pop_front();
	assert(!p->Aborted());

	threads_[p] = ThreadPtr(new boost::thread(Job(p, this)));
}

void AsyncTaskServer::AbortAll()
{
	tasks_.clear();
	for(std::map<Task::Ptr, ThreadPtr>::iterator i = threads_.begin(); i != threads_.end(); ++i)
		Abort(i->first);
}

void AsyncTaskServer::Abort(Task::Ptr p)
{
	if(threads_.find(p) != threads_.end())
	{
		p->Abort();
		threads_[p]->join();
	}
	else
	{
		for(std::list<Task::Ptr>::iterator i = tasks_.begin(); i != tasks_.end(); ++i)
			if(*i == p)
			{
				tasks_.erase(i);
				break;
			}
	}
}

void AsyncTaskServer::Done(Task::Ptr p)
{
	io_.post(boost::bind(&AsyncTaskServer::Complete, this, p));
}

bool AsyncTaskServer::Has(Task::Ptr p) const
{
	return threads_.find(p) != threads_.end() || std::find(tasks_.begin(), tasks_.end(), p) != tasks_.end();
}

void AsyncTaskServer::Complete(Task::Ptr p)
{
	assert(threads_.find(p) != threads_.end());
	threads_[p]->join();
	threads_.erase(p); //BEFORE Complete() so now work is not busy
	if(!p->Aborted()) p->Complete();
	Update();
}


