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

#ifndef TRAFCOUNTER_H
#define TRAFCOUNTER_H
#include <time.h>

struct traf_limit{};
class TrafMeter{
	int max_in, max_out;
	int cur_in, cur_out;
	int last_in, last_out;
	int avr_in, avr_out;
	time_t cur_time;
	void Update();
public:
	int TakeIn(int n);
	int TakeOut(int n);
	int GetLastIn() ;
	int GetLastOut() ;
	int GetCurIn() ;
	int GetCurOut() ;
	int GetAvrIn() ;
	int GetAvrOut() ;
	int GetMaxIn();
	int GetMaxOut();
	void SetMaxIn(int max);
	void SetMaxOut(int max);
	void Set(int maxi, int maxo);
	TrafMeter();
	TrafMeter(int maxi, int maxo);
	
};

#endif //TRAFCOUNTER_H
