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
#include <boost/function.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/thread.hpp>

class Application;

class AsyncTaskServer
{
	typedef boost::function1<void, AsyncTask::Ptr> CompletionHandler;

public:
	enum { HIGH, NORMAL, LOW };
	AsyncTaskServer(Application& app): app_(app), active_(false) {} 
	void Add(AsyncTask::Ptr, int priority, CompletionHandler handler);

private:
	struct Job
	{
		Job(AsyncTask::Ptr p, AsyncTaskServer& serv): 
			pTask(p), server(serv) {} 

		void operator()()
		{
			pTask->Run();
			server.OnCompleted();
		}

		AsyncTask::Ptr pTask;
		AsyncTaskServer& server;
	};

	struct Task
	{
		Task(AsyncTask::Ptr pt, int prior, CompletionHandler hnd):
			pTask(pt), priority(prior), handler(hnd) {}
		Task() {} 
		AsyncTask::Ptr pTask;
		int priority;
		CompletionHandler handler;
	};

	friend bool operator< (const Task&, const Task&);
	typedef std::priority_queue <Task> TasksQueue;
	typedef boost::shared_ptr<boost::thread> ThreadPtr;

	void OnCompleted();
	void JobDone();
	void OnTask();

	Application& app_;
	TasksQueue queue_;
	bool active_;
	Task currentTask_;
	ThreadPtr pThread_;
};

bool operator< (const AsyncTaskServer::Task& t1, const AsyncTaskServer::Task& t2);

#endif //ASYNCTASKSERVHER_HPP

