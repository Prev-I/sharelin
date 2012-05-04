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

#include <cassert>

#include <boost/static_assert.hpp>

#include <sys/types.h>
#include <sys/uio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

#include "asyncfile.hpp"

namespace fio {

void AsyncFile::open(const std::string& name, mode_t flags)
{
	if(opened()) 
		throw AlreadyOpened();

	BOOST_STATIC_ASSERT(sizeof(size_type) >= 8);

	int posix_flags = 0;

	if(flags & (mode::read | mode::write)) 
		posix_flags = O_RDWR | O_CREAT; 
	else if(flags & mode::read)
		posix_flags = O_RDONLY;
	else if(flags & mode::write)
		posix_flags = O_WRONLY | O_CREAT;
	else 
		throw error::BadMode();


	fd_ = open(name.c_str(), posix_flags, S_IRUSR | S_IWUSR);

	if(fd_ != -1) flags_ = flags;
	else 
		throw error::SystemError(errno);
}

void AsyncFile::sync()
{
	if( !(mode_ & mode::write) )
		throw error::BadMode();

	fsync(fd_);
}

AsyncFile::~AsyncFile()
{
	if(flags_ == fio::none) 
		assert(fd_ == -1);
	else
	{
		assert(fd_ != -1);
		close(fd_);
	}
}


void AsyncFile::read(char* buffer, size_type length, size_type offset) const
{
	const size_type result = pread(fd_, static_cast <void*> (buffer), length, offset);

       	if( result != length )
		throw error::SystemError(errno);
}

void AsyncFile::write(const char* buffer, size_type length, size_type offset)
{
	const size_type result = pwrite(fd_, static_cast <const void*> (buffer), length, offset);
       
	if(result != length)
		throw error::SystemError(errno);
}

void AsyncFile::close()
{
	if(mode_ != mode::none)
	{
		close(fd_);
		fd_ = -1;
		mode_ = mode::none;
	}
}

} // namespace fio
