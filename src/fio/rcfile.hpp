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

#ifndef FIO_RCFILE_HPP
#define FIO_RCFILE_HPP

#include <string>

#include "asyncfile.hpp"

namespace fio { 

class RcFile
{
public:
	RcFile(const std::string& n, mode_t m):
		name_(n), mode_(m), refs_(0) {}

	void read(char*, const FileRange&);
	void write(const char*, const FileRange&);
	void sync() { file_.sync(); }

	void increase_refs();
	void decrease_refs();

private:
	std::string name_;
	mode_t mode_;
	unsigned int refs_;
	AsyncFile file_;
};
	
} // namespace fio

#endif // FIO_RCFILE_HPP


