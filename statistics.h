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
	uint32 uploaded_mb; //megabytes
	uint32 uploaded_bytes; //bytes
	uint32 time_started;
	uint32 max_uptime;
	uint32 time_saved;
	void Update();
	bool enabled;
	Mutex mx_save;
	
public:
	void Save();
	void Uploaded(int n);
	void Enable();
	Statistics();
	~Statistics();

};

#endif //STATISTICS_H
