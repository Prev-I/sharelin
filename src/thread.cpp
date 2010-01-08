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

#include <assert.h>
#include "thread.h"
#include <iostream>
#include "verbose.h"

int Thread::Start()
{
	return pthread_create(&thread_id, NULL, &loop_starter, this);
}
void* Thread::loop_starter(void* p){
	((Thread*)p)->StartRun();
	return 0;
}

void Thread::StartRun(){
	Run();
}

void Thread::Wait()
{
	pthread_join(thread_id, 0);
}
void Thread::CancelPoint()
{
	pthread_testcancel();
}
void Thread::Exit()
{
	pthread_exit(0);
}

void Thread::Cancel()
{
	pthread_cancel(thread_id);
}

Mutex::Mutex(): locked(false)
{
	pthread_mutex_init (&mutex, NULL);
}

bool Mutex::Lock()
{
	//assert if recursive locking
	if(locked && locker_id == pthread_self()) {
		verb.fix << "FIXME: recursive lock in thread " << locker_id << verb.flush;
		assert(!"we should not be here");
		return false;
	} else {
		pthread_mutex_lock(&mutex);
		locker_id = pthread_self();
		locked = true;
		return true;
	}
}

void Mutex::Unlock()
{
	pthread_mutex_unlock(&mutex);
	locked = false;
}

MLock::MLock(Mutex& mutex){
	p_mutex = &mutex;
	if( !p_mutex->Lock() ) p_mutex = 0;
//	pthread_mutex_lock(p_mutex);
}
MLock::~MLock()
{
	Unlock();
}

void MLock::Unlock()
{
	if(p_mutex) p_mutex->Unlock();
}
