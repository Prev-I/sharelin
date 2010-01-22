/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov <wieldar@gmail.com>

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

#include <sys/time.h>
#include "period.hpp"
#include <stdlib.h>

using namespace Time;

void Period::SetMilliseconds(unsigned int n, InitWait w)
{
	sec_ = n / 1000;
	usec_ = (n % 1000) * 1000;
	nextSec_ = nextUsec_ = 0;
	
	if(w == LONG_WAIT)
		Update();
	else if(w == RAND_WAIT)
	{
		Update();
		nextSec_ -= sec_ > 0 ? rand() % sec_ : 0;
		nextUsec_ -= nextUsec_ > 0 ? rand() % nextUsec_ : 0;
	}
}

void Period::SetSeconds(unsigned int n, InitWait w)
{
	SetMilliseconds(n * 1000, w);
}

void Period::SetMinutes(unsigned int n, InitWait w)
{
	SetSeconds(n * 60, w);
}

void Period::SetHours(unsigned int n, InitWait w)
{
	SetMinutes(n * 60, w);
}

void Period::Update()
{
	timeval tv;
	gettimeofday(&tv, 0);
	unsigned int x = tv.tv_usec + usec_;
	nextSec_ = tv.tv_sec + sec_ + x / (1000*1000);
	nextUsec_ = x % (1000*1000);
}

bool Period::Set()
{
	timeval tv;
	gettimeofday(&tv, 0);
	if(tv.tv_sec < nextSec_) 
		return false;
	if(tv.tv_sec > int(nextSec_) || tv.tv_usec > int(nextUsec_))
	{
		Update();
		return true;
	}
	return false;
}

Period::Period()
{
	nextSec_ = 0;
	nextUsec_ = 0;
}

