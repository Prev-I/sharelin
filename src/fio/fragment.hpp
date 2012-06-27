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

#ifndef FIO_FRAGMENT_HPP
#define FIO_FRAGMENT_HPP

#include "integrity.hpp"
#include "filerange.hpp"

namespace fio {

class Fragment: public FileRange
{
public:
	Fragment(): 
		status_(integrity::NONE) {}

	Fragment(const FileRange& r, integrity::Type s = integrity::NONE): 
		FileRange(r), status_(s) {}

	Fragment(file_size_t offset, file_size_t length, integrity::Type s = integrity::NONE): 
		FileRange(offset, length), status_(s) {}

	integrity::Type status() const { return status_; };
	void status(integrity::Type s) { status_ = s; }

private:
	integrity::Type status_;
};

} // namespace fio

#endif // FIO_FRAGMENT_HPP

