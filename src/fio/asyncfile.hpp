/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2010  Andrey Stroganov <savthe@gmail.com>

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

#ifndef FIO_ASYNCFILE_HPP
#define FIO_ASYNCFILE_HPP

#include <string>

#include "defs.hpp"
#include "mode.hpp"

namespace fio {

class AsyncFile
{
public:
	typedef off_t size_type;

	AsyncFile(): 
		fd_(-1), mode_(mode::none) {}

	virtual ~AsyncFile();

	void open(const std::string&, mode_t);
	void close();

	void read(char*, size_type length, size_type offset) const;
	void write(const char*, size_type length, size_type offset);

	bool opened() const { return mode_ != mode::none; }
	mode_t get_mode() const { return mode_; }

	void sync();

private:
	int fd_;
	mode_t mode_;
};

} // namespace fio

#endif // FIO_ASYNCFILE_HPP


