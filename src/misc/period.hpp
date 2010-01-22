/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#ifndef PERIOD_HPP
#define PERIOD_HPP

#include <ctime>

namespace Time {

enum InitWait {LONG_WAIT, DONT_WAIT, RAND_WAIT};

class Period
{
public:

	Period();

	void SetMilliseconds(unsigned int n, InitWait w = DONT_WAIT);
	void SetSeconds(unsigned int n, InitWait w = DONT_WAIT);
	void SetMinutes(unsigned int n, InitWait w = DONT_WAIT);
	void SetHours(unsigned int n, InitWait w = DONT_WAIT);

	bool Set();

private:
	void Update();

	std::time_t sec_;
	unsigned int usec_;
	std::time_t nextSec_;
	unsigned int nextUsec_;
};

} //Time


#endif //PERIOD_HPP
