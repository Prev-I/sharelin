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

#include <stdexcept>
//#include <iostream>
#include <cassert>

#include <boost/system/system_error.hpp>
#include <boost/static_assert.hpp>

#include <sys/types.h>
#include <sys/uio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

#include "asyncfile.hpp"

using namespace boost::system;

namespace fio {

AsyncFile::AsyncFile():
	fd_(-1)
{
}

void AsyncFile::open(const std::string& fileName, int flags)
{
	BOOST_STATIC_ASSERT(sizeof(off_t) >= 8);

	if(opened()) throw std::logic_error("file is already opened");

	int posix_flags = 0;
	const mode_t mode = S_IRUSR | S_IWUSR;

	if(flags & CREATE) posix_flags |= O_CREAT;

	if(flags & (READ | WRITE)) posix_flags |= O_RDWR;
	else if(flags & READ) posix_flags |= O_RDONLY;
	else if(flags & WRITE) posix_flags |= O_WRONLY;

	fd_ = ::open(fileName.c_str(), posix_flags, mode);

	if(fd_ == -1)
		throw system_error(errno, get_system_category());
}

void AsyncFile::sync()
{
	fsync(fd_);
}

AsyncFile::~AsyncFile()
{
	close();
}


void AsyncFile::read(char* buffer, int64 length, int64 offset)
{
	const int n = pread(fd_, static_cast <void*> (buffer), length, offset);

	if(n == -1)
		throw system_error(errno, get_system_category());
	else if(n != length)
		throw std::runtime_error("pread returned less than requested");
}

void AsyncFile::write(const char* buffer, int64 length, int64 offset)
{
	const int n = pwrite(fd_, static_cast <const void*> (buffer), length, offset);

	if(n == -1)
		throw system_error(errno, get_system_category());
	else if(n != length)
		throw std::runtime_error("pwrite returned less than requested");
}

void AsyncFile::close()
{
	if(opened())
	{
		::close(fd_);
		fd_ = -1;
	}
}

} // namespace fio
