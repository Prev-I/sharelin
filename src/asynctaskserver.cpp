/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2010  Andrey Stroganov <savthe@gmail.com>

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

#include "asynctaskserver.hpp"
#include <assert.h>
#include "application.hpp"
#include "io.hpp"

bool operator< (const AsyncTaskServer::Task& t1, const AsyncTaskServer::Task& t2)
{
	return t1.priority < t2.priority;
}

void AsyncTaskServer::Add(AsyncTask::Ptr pTask, int priority, AsyncTaskServer::CompletionHandler handler)
{
	queue_.push(Task(pTask, priority, handler));
	OnTask();
}

void AsyncTaskServer::OnTask()
{
	if(active_) return;
	while(!queue_.empty() && queue_.top().pTask->Cancelled())
		queue_.pop();
	if(queue_.empty()) return;

	assert(!pThread_);
	assert(!queue_.empty());
	currentTask_ = queue_.top();
	queue_.pop();

	pThread_ = ThreadPtr(new boost::thread(Job(currentTask_.pTask, *this)));
	active_ = true;
}

void AsyncTaskServer::OnCompleted()
{
	app_.io.post(boost::bind(&AsyncTaskServer::JobDone, this));
}

void AsyncTaskServer::JobDone()
{
	try { pThread_->join(); }
	catch (...) {}

	pThread_.reset();

	AsyncTask::Ptr pTask = currentTask_.pTask;
	if(!pTask->Cancelled())
		currentTask_.handler(pTask);
	active_ = false;
	if(!queue_.empty())
		OnTask();

}


