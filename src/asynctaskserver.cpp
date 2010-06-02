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
#include <iostream>


namespace async_task {

bool operator< (const Server::Job& job1, const Server::Job& job2)
{
	return job1.priority < job2.priority;
}

void Server::RunJob()
{
	if(active_) return;
	while(!jobs_.empty() && jobs_.top().pTask->Cancelled())
		jobs_.pop();
	if(jobs_.empty()) return;

	std::cout << "ONTASK" << std::endl;
	assert(!pThread_);
	assert(!jobs_.empty());
	active_ = true;

	std::cout << "RUNNING THREAD" << std::endl;
	pThread_ = ThreadPtr(new boost::thread(jobs_.top()));
	jobs_.pop();
}

void Server::JobDone(Task::Ptr p)
{
	std::cout << "POSTING DONE" << std::endl;
	io_.post(boost::bind(&Server::Complete, this, p));
}

void Server::Complete(Task::Ptr p)
{
	try { pThread_->join(); }
	catch (...) {}
	std::cout << "JOB IS DONE" << std::endl;

	pThread_.reset();

	if(!p->Cancelled()) p->Complete();
	active_ = false;
	if(!jobs_.empty()) RunJob();
}

} //namespace async_task

