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

#include <time.h>
#include "trafmeter.h"
TrafMeter::TrafMeter()
{
	max_in = max_out = 0;
	cur_in = cur_out = last_in = last_out = avr_in = avr_out = 0;
	cur_time = 0;
}

TrafMeter::TrafMeter(int maxi, int maxo)
{
	max_in = maxi;
	max_out = maxo;
	cur_in = cur_out = last_in = last_out = 0;
	cur_time = 0;
}

void TrafMeter::Update()
{
	if(cur_time == time(0)) return;
	cur_time = time(0);
	last_in = cur_in;
	last_out = cur_out;
	avr_in = (avr_in + cur_in)/2;
	avr_out = (avr_out + cur_out)/2;
	cur_in = 0;
	cur_out = 0;
	
}

int TrafMeter::TakeIn(int n)
{
	Update();
/*	int take = 0;
	if(cur_in + max <= max_in) 
		take = max;
	
	if(max_in == 0) take = max;
	cur_in += take;
	*/
	cur_in += n;
	return n;
	
}

int TrafMeter::TakeOut(int n)
{
	Update();
//	int take = 0;
/*	if(cur_out + max > max_out) 
		take = max_out - cur_out;
	else take = max;*/
//	if(cur_out + max <= max_out) 
//		take = max;
//	if(max_out == 0) take = max;
//	cur_out += take;
	cur_out += n;
	return n;
	
}
int TrafMeter::GetMaxIn()
{
	Update();
	return max_in;
}

int TrafMeter::GetMaxOut()
{
	Update();
	return max_out;
}

int TrafMeter::GetLastIn() 
{
	Update();
	return last_in;
}

int TrafMeter::GetLastOut() 
{
	Update();
	return last_out;
}

int TrafMeter::GetAvrIn() 
{
	Update();
	return avr_in;
}

int TrafMeter::GetAvrOut() 
{
	Update();
	return avr_out;
}

int TrafMeter::GetCurIn() 
{
	Update();
	return cur_in;
}

int TrafMeter::GetCurOut() 
{
	Update();
	return cur_out;
}

void TrafMeter::SetMaxIn(int max)
{
	max_in = max;
	Update();
}

void TrafMeter::SetMaxOut(int max)
{
	max_out = max;
	Update();
}

void TrafMeter::Set(int maxi, int maxo)
{
	max_in = maxi;
	max_out = maxo;
	Update();
}
