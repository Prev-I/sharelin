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

#include <boost/static_assert.hpp>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdexcept>
#include <iostream>
#include <assert.h>

#include "asyncfile.hpp"

namespace fio {

AsyncFile::AsyncFile():
	fd_(-1),
	mode_(iom::NONE)
{
}

void AsyncFile::Open(const std::string& fileName, mode_t mode)
{
	BOOST_STATIC_ASSERT(sizeof(off_t) >= 8);

	int posixFlags = 0;
	const ::mode_t md = S_IRUSR | S_IWUSR;

	if(Opened()) throw error::AlreadyOpened();

	switch (mode)
	{
		case iom::READ: posixFlags = O_RDONLY; break;
		case iom::WRITE: posixFlags = O_WRONLY | O_CREAT; break;
		case iom::RW: posixFlags = O_RDWR | O_CREAT; break;
		default: throw error::BadMode();
	}

	fd_ = open(fileName.c_str(), posixFlags, md);

	if(fd_ != -1) mode_ = mode;
	else throw error::SystemError(errno, "open() failed");
}

void AsyncFile::Sync()
{
	fsync(fd_);
}

AsyncFile::~AsyncFile()
{
	if(mode_ == iom::NONE) assert(fd_ == -1);
	else
	{
		assert(fd_ != -1);
		close(fd_);
	}
}


void AsyncFile::Read(char* buffer, int64 length, int64 offset)
{
	if(pread(fd_, static_cast <void*> (buffer), length, offset) != length)
		throw error::SystemError(errno, "pread() failed");
}

void AsyncFile::Write(const char* buffer, int64 length, int64 offset)
{
	if(pwrite(fd_, static_cast <const void*> (buffer), length, offset) != length)
		throw error::SystemError(errno, "pwrite() failed");
}

void AsyncFile::Close()
{
	if(Opened())
	{
		close(fd_);
		mode_ = iom::NONE;
		fd_ = -1;
	}
}

bool AsyncFile::Opened() const
{
	return mode_ != iom::NONE;
}

} // namespace fio
