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

#ifndef FIO_INTEGRITY_HPP
#define FIO_INTEGRITY_HPP

namespace fio {

typedef unsigned char integrity_t;

namespace integrity {

enum {
	NONE = 0, 
	VALID = 1, 
	INVALID = 1 << 1, 
	ACTIVE = 1 << 2, 
	EMPTY = 1 << 3,
	FULL = 1 << 4,
	VALIDATABLE = 1 << 5
};

void throw_if_nonsense(integrity_t from, integrity_t to);

} //namespace integrity

} // namespace fio

#endif // FIO_INTEGRITY_HPP


