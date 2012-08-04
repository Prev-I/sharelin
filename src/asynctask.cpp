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

#include "asynctask.hpp"
/*
#include "async_task_server.hpp"

namespace async_task {

bool Work::Busy() const
{
	return server_.Has(pTask_.lock());
}

void Work::Start(WrapPtr p)
{
	pTask_ = p;
	server_.Add(p);
}

void Work::Abort()
{
	server_.Abort(pTask_.lock());
}

} //namespace async_task
*/
