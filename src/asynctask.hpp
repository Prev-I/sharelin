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

#ifndef ASYNCTASK_HPP
#define ASYNCTASK_HPP

#include <boost/shared_ptr.hpp>
#include <string>

namespace async_task {

enum { HIGH, NORMAL, LOW };

struct Result
{
	Result(): status(0) {}
	unsigned int status;
	std::string message;
};

class Task
{
public:
	typedef boost::shared_ptr <Task> Ptr;
	Task(): cancelled_(false) {}
	bool Cancelled() { return cancelled_; }
	void Cancel() { cancelled_ = true; }
	virtual void Run() = 0;
	virtual void Complete() = 0;
	virtual ~Task() {} 

private:
	bool cancelled_;
};

class Handle
{
public:
	friend class Server;
	Handle() {}
	Handle(Task::Ptr p): pTask(p) {}
	void Reset() { pTask.reset(); }
	bool Valid() const { return pTask; }
	operator bool() { return Valid(); }
private:
	Task::Ptr pTask;
};

} // namespace async_task

#endif //ASYNCTASK_HPP

