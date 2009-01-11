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

#ifndef PERIOD_H
#define PERIOD_H

class Period{
	unsigned int sec;
	unsigned int usec;
	unsigned int next_sec;
	unsigned int next_usec;
	void Update();

public:
	bool Set(unsigned int ms);
	bool Set();
	Period();
	Period(unsigned int ms);
};



#endif //PERIOD_H
