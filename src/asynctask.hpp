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
	AsyncTask(): completed_(false), valid_(true) {}
	typedef boost::shared_ptr <AsyncTask> Ptr;
	bool Valid() const { return valid_; }
	void Cancel() { valid_ = false; }
	virtual void Do() = 0;
	bool Completed() const { return completed_; }
	void SetCompleted() { completed_ = true; }

private:
	bool completed_;
	bool valid_;
};

#endif //ASYNCTASK_HPP

