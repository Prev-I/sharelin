/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov <savthe@gmail.com>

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

#ifndef G2STATS_HPP
#define G2STATS_HPP

#include <ctime>
#include <string>

namespace G2 {

struct Statistics
{
	Statistics(): hubs(0), leaves(0), uniques(0), timestamp(0) {}
	unsigned int hubs;
	unsigned int leaves;
	unsigned int uniques;
	std::time_t timestamp;
};

} //namespace G2

#endif //G2STATS_HPP

