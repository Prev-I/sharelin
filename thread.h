/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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

#ifndef THREAD_H
#define THREAD_H
#include <pthread.h>
class Thread{
	pthread_t thread_id;
	static void* loop_starter(void* );
	private:
		void StartRun();
	protected:
		virtual void Run() = 0;
		void Exit();
	public:
		virtual int Start();
		void CancelPoint();
		void Cancel();
		void Wait();

};



class MLock;
class Mutex{
	friend class MLock;
	pthread_mutex_t mutex;
	public:
		Mutex();
		void Lock();
		void Unlock();
};

class MLock{
	pthread_mutex_t* p_mutex;
	public:
		MLock(pthread_mutex_t& mutex);
		MLock(Mutex& mutex);
		void Unlock();
		~MLock();
};
#endif //THREAD_H
