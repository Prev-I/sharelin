/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2012  Andrey Stroganov <savthe@gmail.com>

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

#include "smartfile.hpp"

namespace fio {

void RcFile::read(char* v, const FileRange& r)
{
	file_.read(v, r.length(), r.offset());
}

void RcFile::write(const char* v, const FileRange& r)
{
	file_.write(v, r.length(), r.offset());
}

void RcFile::increase_refs()
{
	if(refs_ == 0)
		file_.open(name_, mode_);
	++refs_;
}

void RcFile::decrease_refs()
{
	assert(refs_);
	--refs_;

	if(refs_ == 0)
		file_.close();
}

} // namespace fio

