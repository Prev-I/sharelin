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
#include <map>

#define MIN(a, b) a < b ? a : b

int ConvertMode(int m)
{
	int mm = 0;
	
	if(m & AF_CREATE) mm |= O_CREAT;
	
	if((m & AF_READ) && (m & AF_WRITE)) mm |= O_RDWR;
	else if (m & AF_READ) mm |= O_RDONLY;
	else if (m & AF_WRITE) mm |= O_WRONLY;
	
	return mm;
}

static std::map <std::string, AFObject*> af_map;
static Mutex af_mutex;

bool AFObject::Attach(AsyncFile* p_afile, const std::string& name, int mode) 
{
	assert(p_afile->p_afobject == 0);
	AFObject* p = 0;
	MLock lock(af_mutex);
	std::map <std::string, AFObject*>::iterator i = af_map.find(name);
	if(i == af_map.end()) {
		int fd = open(name.c_str(), ConvertMode(mode));
		if(fd < 0) return false;
	
		if( (mode & AF_CREATE) && fchmod(fd, S_IRUSR | S_IWUSR) == -1) {
			close(fd); //TODO unlink?
			return false;
		}
		
		p = new AFObject();
		p->file_name = name;
		p->mode = mode;
		p->fd = fd;
		p->refs = 1;
		af_map[name] = p;
	} else {
		p = i->second;
		if(p->mode | mode != p->mode) {
			//we need to extand the mode
			if(!p->ChangeMode(p->mode | mode)) 
				return false;
		}
		
		p->refs++;
	}
	
	//std::cout << "AFObject: opening " << name << " refs: " << p->refs << std::endl;
	
	p_afile->p_afobject = p;
	
	return true;
}

void AFObject::Detach(AsyncFile* p_afile)
{
	MLock lock(af_mutex);
	if(p_afile->p_afobject) {
		AFObject* p = p_afile->p_afobject;
		p_afile->p_afobject = 0;
		p->refs--;
		if(p->refs == 0) {
			//std::cout << "AFObject: closing " << p->file_name << std::endl;
			close(p->fd);
			af_map.erase(p->file_name);
			delete p;
		}
	}
}

AFObject::AFObject ()
{
	fd = -1;
	mode = 0;
	broken = false;
}

/*bool AFObject::Open(const std::string& fname, int m)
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
}*/

int AFObject::Mode()
{
	return mode;
}

bool AFObject::ChangeMode(int m)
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

/*void AFObject::Close()
{
	MLock lock(mx);
	close(fd);
	fd = -1;
	mode = 0;
}*/

bool AFObject::Assign(const std::string& name)
{
	if(fd < 0) return false; //file isn't opened
	MLock lock1(af_mutex);
	MLock lock2(mx);
	close(fd);
	af_map.erase(file_name);
	af_map[name] = this;
	file_name = name;
	fd = open(file_name.c_str(), ConvertMode(mode)); //TODO clear TRUNC bit
	broken = fd < 0;
	return !broken;
}

/*bool AFObject::Rename(const std::string& name)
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
}*/
bool AFObject::Good()
{
	return !broken;
}

uint64 AFObject::Size()
{
	int64 sz = lseek(fd, 0, SEEK_END);
	if(sz < 0)
		broken = true;
	return sz >= 0 ? uint64(sz) : 0;
}

/*AFObject::~AFObject()
{
	if(fd >= 0) Close();
}*/

int AFObject::Read(byte* p_buf, int64 offset, int64 length)
{
	MLock lock(mx);
	return broken ? -1 : pread(fd, p_buf, length, offset);
}

int AFObject::Write(const byte* p_buf, int64 offset, int64 length)
{
	MLock lock(mx);
	return broken ? -1 : pwrite(fd, p_buf, length, offset);
}

AsyncFile::AsyncFile()
{
	p_afobject = 0;
	offset = 0;
}

AsyncFile::AsyncFile(const std::string& fname, int m)
{
	p_afobject = 0;
	offset = 0;
	Open(fname, m);
}

bool AsyncFile::Open(const std::string& fname, int m)
{
	return AFObject::Attach(this, fname, m);
}

uint64 AsyncFile::Size() 
{
	return p_afobject ? p_afobject->Size() : -1;
}

bool AsyncFile::Good()
{
	return p_afobject && p_afobject->Good();
}

int AsyncFile::Read(byte* p_buf, int64 off, int64 len)
{
	return p_afobject ? p_afobject->Read(p_buf, off, len) : 0;
}

int AsyncFile::Read(byte* p_buf, int64 len)
{
	if(p_afobject == 0) return 0;
	int n = p_afobject->Read(p_buf, offset, len);
	if(n > 0) offset += n;
	return n;
}

int AsyncFile::Write(const byte* p_buf, int64 off, int64 len)
{
	return p_afobject ? p_afobject->Write(p_buf, off, len) : 0;
}

int AsyncFile::Write(const byte* p_buf, int64 len)
{
	if(p_afobject == 0) return 0;
	int n = p_afobject->Write(p_buf, offset, len);
	if(n > 0) offset += n;
	return n;
}

int64 AsyncFile::Seek(int64 off)
{
	offset = off;
	return Seek();
}

int64 AsyncFile::Seek()
{
	return offset;
}

bool AsyncFile::Assign(const std::string& name)
{
	return p_afobject && p_afobject->Assign(name);
}

void AsyncFile::Close()
{
	AFObject::Detach(this);
}

AsyncFile::~AsyncFile()
{
	Close();
}
