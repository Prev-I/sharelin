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

#ifndef ASYNC_TASK_SERVER_HPP
#define ASYNC_TASK_SERVER_HPP

#include <list>
#include <map>
#include "asynctask.hpp"
#include "asyncfunction.hpp"
#include <boost/function.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/thread.hpp>
#include <boost/asio.hpp>

class AsyncTaskServer: public boost::noncopyable
{
public:
	AsyncTaskServer(boost::asio::io_service& io, unsigned int sz): io_(io), size_(sz) {} 

	void Add(async_task::Task::Ptr);
	void Abort(async_task::Task::Ptr); 
	bool Has(async_task::Task::Ptr) const;
	void AbortAll();

private:
	struct Job
	{
		Job(async_task::Task::Ptr p, AsyncTaskServer* pServ): 
			pTask(p), pServer(pServ) {} 

		void operator()()
		{
			pTask->Run();
			pServer->Done(pTask);
		}

		async_task::Task::Ptr pTask;
		AsyncTaskServer* pServer;
	};

	typedef boost::shared_ptr<boost::thread> ThreadPtr;
	void Update();
	void Done(async_task::Task::Ptr);
	void Complete(async_task::Task::Ptr);

	boost::asio::io_service& io_;
	std::list <async_task::Task::Ptr> tasks_;
	std::map<async_task::Task::Ptr, ThreadPtr> threads_;
	unsigned int size_;
	
};

#endif //ASYNC_TASK_SERVHER_HPP

