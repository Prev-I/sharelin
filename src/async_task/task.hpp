/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2012 Andrey Stroganov <savthe@gmail.com>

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

#ifndef NSASYNC_TASK_TASK_HPP
#define NSASYNC_TASK_TASK_HPP

#include <string>

#include <boost/shared_ptr.hpp>
#include <boost/function.hpp>
#include <boost/thread.hpp>

namespace async_task {

typedef boost::function<void()> Callback;

class Task
{
public:
	Task(Callback task, Callback handler, const std::string& name): 
		task_(task), handler_(handler), cancel_(false), name_(name) {}

	void run(Callback);
	void join() { thread_.join(); }
	bool cancelled() const { return cancel_; }
	void cancel() { cancel_ = true; thread_.join(); }
	void done();
	std::string name() const { return name_; }

private:
	void async_run();

	boost::thread thread_;
	Callback task_;
	Callback async_handler_;
	Callback handler_;
	bool cancel_;
	std::string name_;
};

typedef boost::shared_ptr<Task> TaskPtr;
/*
class ITask
{
public:
	virtual void run() = 0;
	virtual void cancel() = 0;
	virtual void done() = 0;
};

template <typename T>
class Task
{
public:
	typedef boost::function<void()> Handler;

	Task(const T& t, Handler h): task_(t), handler_(h) {}
	void cancel() 
	{ 
		Handler h;
		h.swap(handler_);
	}

	void run() { task_(); }

	void done()
	{
		Handler h;
		h.swap(handler_);
		if(h) h();
	}

private:
	T& task_;
	Handler handler_;
};

typedef boost::shared_ptr<ITask> TaskPtr;
*/

} // namespace async_task

#endif //NSASYNC_TASK_TASK_HPP

