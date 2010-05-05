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

#include "asynctaskserver.hpp"
#include <assert.h>

void AsyncTaskServer::OnTimer()
{
	while(!queue_.empty() && !queue_.top().pTask->Valid())
		queue_.pop();

	if(queue_.empty()) return;

	AsyncTask::Ptr pTask = queue_.top().pTask;	
	assert(pTask->Valid());
	pTask->Do();
	if(pTask->Completed())
	{
		queue_.top().handler(pTask);
		queue_.pop();
	}

}

bool operator< (const AsyncTaskServer::Task& t1, const AsyncTaskServer::Task& t2)
{
	return t1.priority < t2.priority;
}

