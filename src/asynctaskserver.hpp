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

#include <list>
#include "asynctask.hpp"
#include <boost/function.hpp>

class AsyncTaskServer
{
	struct Job
	{
		Job(AsyncTaskServer& serv, AsyncTask::Ptr p): 
			server(serv), pTask(p) {} 

		AsyncTaskServer& server;
		AsyncTask::Ptr pTask;
		void operator()()
		{
			pTask->Run();
			server->JobCompleted();
		}
	};

	typedef boost::function1<void, ID> CompletionHandler;
public:
	enum { HIGH, NORMAL, LOW };
	void Add(AsyncTask::Ptr, int priority, CompletionHandler handler);
	void OnTimer();

private:
	struct Task
	{
		AsyncTask::Ptr pTask;
		CompletionHandler handler;
		int priority;
	};
	friend bool operator< (const Task&, const Task&);
	typedef std::priority_queue <Task> TasksQueue;

	TasksQueue queue_;
};

bool operator< (const AsyncTaskServer::Task& t1, const AsyncTaskServer::Task& t2);

#endif //ASYNCTASKSERVHER_HPP

