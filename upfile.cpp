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

#include <fcntl.h>
#include "upfile.h"
#include "misc.h"
#include "thread.h"
static std::map<std::string, FileDescriptor> mapfds;
static Mutex mx_fds;
void ShowMap()
{
	//MLock lock(mx_fds);
	std::cout << "FDMAP" << std::endl;
	std::map<std::string, FileDescriptor>::iterator i;
	for(i = mapfds.begin(); i != mapfds.end(); i++){
		std::cout << i->first << "   fd:" << i->second.fd << "   cn:" << i->second.count << std::endl;
	}
	std::cout << std::endl;
		
}
bool UpFile::CreateFD(UpFile* p)
{
	MLock lock(mx_fds);
	if(mapfds.find(p->file_name) == mapfds.end()) {
		int fd = open(p->file_name.c_str(), O_RDONLY);
		//std::cout << "Opened: " << fd <<std::endl;
		if(fd < 0) return false;
		int64 sz = lseek(fd, 0, SEEK_END);
		if(sz < 0){
			close(fd);
			return false;
		}
		mapfds[p->file_name].fd = fd;
		mapfds[p->file_name].size = sz;
		mapfds[p->file_name].count = 0;
	}
	mapfds[p->file_name].count++;
	
	FileDescriptor dsc = mapfds[p->file_name];
	p->size = dsc.size;
	p->fd = dsc.fd;
	//ShowMap();
	return true;
		
}
bool UpFile::EndOfRange() const
{
	return pos > right;
 
}
UpFile::UpFile(): opened(false)
{
}

void UpFile::CloseFD(UpFile* p)
{
	MLock lock(mx_fds);
	std::map<std::string, FileDescriptor>::iterator i = mapfds.find(p->file_name);
	i->second.count--;
	if(i->second.count == 0) {
		close(i->second.fd);
		mapfds.erase(i);
	}
	//ShowMap();
}

UpFile::~UpFile()
{
	Close();
}

std::string UpFile::Name() const
{
	return file_name;
}

bool UpFile::IsClosed() const
{
	return !opened;
}

void UpFile::Close()
{
	if(!opened)return;
	UpFile::CloseFD(this);
	opened = false;
}

bool UpFile::Open(const std::string& fname)
{
	assert(!opened);
	file_name = fname;
	if(!UpFile::CreateFD(this)) return false;
	opened = true;
	return true;
}

int64 UpFile::Size() const
{
	return size;
}

int UpFile::Get(char* buf, int64 len)
{
	assert(buf);
	assert(right >= pos);
	len = MIN(len, right - pos + 1);
	int64 n = lseek(fd, pos, SEEK_SET);
	if(n < 0) {
		std::cout << "lseek() < 0, errno = " << itos(errno) << std::endl;
	//	exit(0);
		return n;
	}
	n = read(fd, buf, len);
	//assert(n>0);
	pos += n;
	return n;
}

void UpFile::Set(int64 l, int64 r)
{
	assert(l < r);
	left = l;
	right = r;
	pos = l;
}
