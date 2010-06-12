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

#ifndef ASYNCTASKSERVER_HPP
#define ASYNCTASKSERVER_HPP

#include <queue>
#include "asynctask.hpp"
#include "asyncfunction.hpp"
#include <boost/function.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/thread.hpp>
#include <boost/asio.hpp>

namespace async_task {

class Server
{
public:

	Server(boost::asio::io_service& io): io_(io), active_(false) {} 
	template <typename T>
	Handle Add(const T& task, int priority = NORMAL)
	{
		Task::Ptr p = Task::Ptr(new T(task));
		jobs_.push(Job(p, priority, this));
		RunJob();
		return Handle(p);
	}

	Handle Add(async_function::Worker w, async_function::Handler h, int priority = NORMAL)
	{
		return Add(async_function::Task(w, h), priority);
	}

	void Cancel(Handle h) { if(h.pTask) h.pTask->Cancel(); }

private:
	struct Job
	{
		Job(): pServer(0) {}
		Job(Task::Ptr p, int pri, Server* pServ): 
			pTask(p), priority(pri), pServer(pServ) {} 

		void Reset() { pTask.reset(); }
		void operator()()
		{
			pTask->Run();
			pServer->JobDone(pTask);
		}

		Task::Ptr pTask;
		int priority;
		Server* pServer;
	};

	friend bool operator< (const Job&, const Job&);
	typedef boost::shared_ptr<boost::thread> ThreadPtr;
	void RunJob();
	void JobDone(Task::Ptr);
	void Complete(Task::Ptr);

	boost::asio::io_service& io_;
	bool active_;
	std::priority_queue <Job> jobs_;
	ThreadPtr pThread_;
	
};

bool operator< (const Server::Job& t1, const Server::Job& t2);

} //namespace async_task


#endif //ASYNCTASKSERVHER_HPP

