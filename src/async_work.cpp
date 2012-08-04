/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2012  Andrey Stroganov <savthe@gmail.com>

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


#include "async_work.hpp"
#include "async_task_server.hpp"

using boost::bind;

void AsyncWork::cancel()
{
	if(task_)
	{
		task_->cancel();
		task_.reset();
		handler_.clear();
	}
}

void AsyncWork::done()
{
	task_.reset();

	Callback h;
	h.swap(handler_);
	h();
}

void AsyncWork::run(Callback w, Callback h, const std::string& name)
{
		if(task_) throw std::logic_error("Work in progress");

		handler_ = h;
		task_.reset(new async_task::Task(w, bind(&AsyncWork::done, this), name));

		server_.attach(task_);
}


