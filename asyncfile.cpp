/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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

#include "asyncfile.h"
#include <assert.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <iostream>

#define MIN(a, b) a < b ? a : b

AsyncFile::AsyncFile ()
{
	fd = -1;
	mode = 0;
	broken = false;
}

int AsyncFile::ConvertMode(int m)
{
	int mm = 0;
	
	if(m & CREATE) mm |= O_CREAT;
	
	if((m & READ) && (m & WRITE)) mm |= O_RDWR;
	else if (m & READ) mm |= O_RDONLY;
	else if (m & WRITE) mm |= O_WRONLY;
	
	return mm;
}

bool AsyncFile::Open(const std::string& fname, int m)
{
	MLock lock(mx);
	assert(fd < 0);
	mode = m;
	fd = open(fname.c_str(), ConvertMode(mode));
	if(fd < 0) return false;
	
	if( (m & CREATE) && fchmod(fd, S_IRUSR | S_IWUSR) == -1) {
		close(fd); //TODO unlink?
		return false;
	}
	
	file_name = fname;
	
	return true;
}

int AsyncFile::Mode()
{
	return mode;
}

bool AsyncFile::ChangeMode(int m)
{
	//TODO clear TRUNC bit
	
	//Try to expand mode
	MLock lock(mx);
	close(fd);
	fd = open(file_name.c_str(), ConvertMode(m));
	if(fd < 0) {
		//Fall back to read only
		fd = open(file_name.c_str(), ConvertMode(mode));
		if(fd < 0) broken = true;
		return false;
	}
		
	mode = m;
	
	return true;
}

void AsyncFile::Close()
{
	MLock lock(mx);
	close(fd);
	fd = -1;
	mode = 0;
}

bool AsyncFile::Rename(const std::string& name)
{
	assert(fd >= 0);
	
	if( mode & READ == 0 ) 
		if(!ChangeMode(mode | READ))
			return false;
	
	int f = open(name.c_str(), O_CREAT | O_WRONLY);
	
	if((f < 0) || fchmod(f, S_IRUSR | S_IWUSR) == -1) broken = true;
	
	int64 i = 0;
	const int BUF_SIZE = 64 * 1024;
	char buf[BUF_SIZE];
	for(int64 i = 0; i < Size() && !broken; i += BUF_SIZE) {
		int len = MIN(BUF_SIZE, Size() - i);
		if(Read((byte*)buf, i, len) < 0) broken = true;
		if(write(f, buf, len) < 0) broken = true;
	}
	close(f);
	
	if(broken) unlink(name.c_str());
	else {
		MLock lock(mx);
		close(fd);
		unlink(file_name.c_str());
		file_name = name;
		fd = open(file_name.c_str(), ConvertMode(mode)); //TODO clear TRUNC bit
		if(fd < 0) broken = true;
	}
	
	return !broken;
}

uint64 AsyncFile::Size()
{
	return lseek(fd, 0, SEEK_END);
}

AsyncFile::~AsyncFile()
{
	if(fd >= 0) Close();
}

int AsyncFile::Read(byte* p_buf, int64 offset, int64 length)
{
	MLock lock(mx);
	return broken ? -1 : pread(fd, p_buf, length, offset);
}

int AsyncFile::Write(const byte* p_buf, int64 offset, int64 length)
{
	MLock lock(mx);
	return broken ? -1 : pwrite(fd, p_buf, length, offset);
}

