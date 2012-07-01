/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010 Andrey Stroganov <savthe@gmail.com>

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

#include <cassert>

#include "integrity.hpp"

namespace fio { namespace integrity {

std::string to_string(integrity_t s)
{
	std::string r;

	if(s & VALID) r.push_back('V');
	if(s & INVALID) r.push_back('I');
	if(s & WRITE) r.push_back('W');
	if(s & EMPTY) r.push_back('E');
	if(s & FULL) r.push_back('F');

	return r;
}

} // namespace integrity
} // namespace fio

