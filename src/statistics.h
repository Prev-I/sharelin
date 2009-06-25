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

#ifndef STATISTICS_H
#define STATISTICS_H

#include "types.h"
#include "thread.h"
class Statistics {
	time_t time_saved;
	void Update();
	bool enabled;
	Mutex mx_save;
	
public:
	uint64 upload; //Kb
	uint64 total_upload; //Kb
	time_t time_started;
	time_t max_uptime;
	
	void Save();
	void Uploaded(uint n);
	void Enable();
	Statistics();
	~Statistics();

};

#endif //STATISTICS_H
