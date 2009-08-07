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

#include <sys/time.h>
#include "period.h"
#include <stdlib.h>

void Period::SetMilliseconds(uint n, InitWait w)
{
	sec = n / 1000;
	usec = (n % 1000) * 1000;
	next_sec = next_usec = 0;
	
	if(w == LONG_WAIT)
		Update();
	else if(w == RAND_WAIT)
	{
		Update();
		next_sec -= sec > 0 ? rand() % sec : 0;
		next_usec -= next_usec > 0 ? rand() % next_usec : 0;
	}
}

void Period::SetSeconds(uint n, InitWait w)
{
	SetMilliseconds(n * 1000, w);
}

void Period::SetMinutes(uint n, InitWait w)
{
	SetSeconds(n * 60, w);
}

void Period::SetHours(uint n, InitWait w)
{
	SetMinutes(n * 60, w);
}

void Period::Update()
{
	timeval tv;
	gettimeofday(&tv, 0);
	unsigned int x = tv.tv_usec + usec;
	next_sec = tv.tv_sec + sec + x / (1000*1000);
	next_usec = x % (1000*1000);
}

bool Period::Set()
{
	//if(sec == 0 && usec == 0) return true;
	timeval tv;
	gettimeofday(&tv, 0);
	if(tv.tv_sec < next_sec) return false;
	if(tv.tv_sec > next_sec || tv.tv_usec > next_usec)
	{
		Update();
		return true;
	}
	return false;
}

Period::Period()
{
	next_sec = 0;
	next_usec = 0;
}
