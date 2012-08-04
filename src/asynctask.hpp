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

/*
#include <boost/shared_ptr.hpp>
#include <boost/weak_ptr.hpp>
#include <string>
#include <stdexcept>
#include "async_task/wrap_ptr.hpp"

class AsyncTaskServer;

namespace async_task {

class WorkerIsBusy: public std::exception
{
public:
	WorkerIsBusy(): std::exception() {}
};

struct Result
{
	Result(): status(0) {}
	unsigned int status;
	std::string message;
};

class Work 
{
public:
	Work(AsyncTaskServer& server): server_(server) {}
	bool Busy() const; 
	void Abort();

	template<typename T>
	void Run(const T& t)
	{
		if(Busy()) throw WorkerIsBusy();
		WrapPtr p(new T(t));
		Start(p);
	}

private:
	void Start(WrapPtr);
	Wrap::WeakPtr pTask_;
	AsyncTaskServer& server_;
};

} // namespace async_task
*/

#endif //ASYNCTASK_HPP

