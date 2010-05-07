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

class AsyncTask
{
public:
	typedef boost::shared_ptr <AsyncTask> Ptr;
	AsyncTask(): cancelled_(false) {}
	bool Cancelled() { return cancelled_; }
	void Cancel() { cancelled_ = true; }
	virtual void Run() = 0;
	virtual ~AsyncTask() {} 

private:
	bool cancelled_;
};

#endif //ASYNCTASK_HPP

