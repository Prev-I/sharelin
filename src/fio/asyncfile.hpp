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

#ifndef ASYNCFILE_HPP
#define ASYNCFILE_HPP

#include <string>
#include <stdexcept>

#include <boost/system/error_code.hpp>

#include "types.hpp"
#include "mode.hpp"
#include "error.hpp"

namespace fio {

class AsyncFile
{
public:
	AsyncFile();
	virtual ~AsyncFile();

	void open(const std::string& fileName, mode_t);
	void close();
	void read(char* buffer, int64 length, int64 offset);
	void write(const char* buffer, int64 length, int64 offset);
	bool opened() const;
	mode_t mode() const { return mode_; }
	void sync();

private:
	int fd_;
	mode_t mode_;
};

} // namespace fio

#endif //ASYNCFILE_HPP

