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

AsyncFile::AsyncFile ()
{
	fd = -1;
	mode = 0;
	broken = false;
}

bool AsyncFile::Open(const std::string& fname, int m)
{
	MLock lock(mx);
	assert(fd < 0);
	fd = open(fname.c_str(), m);
	if(fd < 0) return false;
	
	if( (m & O_CREAT) && fchmod(fd, S_IRUSR | S_IWUSR) == -1) {
		close(fd); //TODO unlink?
		return false;
	}
	
	file_name = fname;
	
	return true;
}

bool AsyncFile::ChangeMode(int m)
{
	//TODO clear TRUNC bit
	
	//Try to expand mode
	MLock lock(mx);
	close(fd);
	fd = open(file_name.c_str(), m);
	if(fd < 0) {
		//Fall back to read only
		fd = open(file_name.c_str(), mode);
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

int64 AsyncFile::Size()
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


/*AsyncFile::AsyncFile(const AsyncFile& f)
{
	p_afobject = f.p_afobject;
	p_afobject->AddClient();
}*/

/*AsyncFile& AsyncFile::operator=(const AsyncFile& f)
{
	if(&f != this){
		p_afobject = f.p_afobject;
		p_afobject->AddClient();
	}
	
	return *this;
}*/

/*void AsyncFileObject::AddClient()
{
	++clients;
}*/
/*
int64 AsyncFileObject::Size()
{
	return lseek(fd, 0, SEEK_END);
}

bool AsyncFileObject::Good()
{
	return !broken;
}

void AsyncFileGeneric::Close()
{
	AsyncFile::Close();
}

int AsyncFileRead::Read(byte* p_buf, int64 offset, int64 length)
{
	return AsyncFile::Read(p_buf, offset, length);
}

int AsyncFileWrite::Write(byte* p_buf, int64 offset, int64 length)
{
	return AsyncFile::Write(p_buf, offset, length);
}

int64 AsyncFileGeneric::Size()
{
	return AsyncFile::Size();
}

bool AsyncFileRead::Open(const std::string& fname)
{
	return AsyncFile::Open(fname, O_RDONLY);
}

bool AsyncFileWrite::Open(const std::string& fname)
{
	return AsyncFile::Open(fname, O_RDWR);
}

bool AsyncFileWrite::Create(const std::string& fname)
{
	return AsyncFile::Open(fname, O_CREAT | O_RDWR);
}

bool AsyncFileGeneric::Good()
{
	return AsyncFile::Good();
}


AsyncFileObject::AsyncFileObject()
{
	fd = -1;
//	clients = 0;
	mode = 0;
	broken = false;
}

AsyncFile::AsyncFile()
{
//	p_afobject = 0;
}

bool AsyncFile::Open(const std::string& fname, int m)
{
	if(fname.empty() || m == 0) return false;
	assert(p_afobject == 0);
	return AsyncFileObject::Attach(p_afobject, fname, m);
	//return p_afobject;
}

void AsyncFile::Close()
{
	std::cout << "CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC" << std::endl;
	AsyncFileObject::Detach(p_afobject);
		
	//assert(p_afobject);
	//p_afobject->Close();
	//p_afobject = 0;
}

bool AsyncFile::Good()
{
	
	//return p_afobject == 0 ? false : p_afobject->Good();
	return p_afobject == 0 ? false : p_afobject->Good();
}

int AsyncFile::Read(byte* p_buf, int64 offset, int64 length)
{
	return p_afobject->Read(p_buf, offset, length);
}
	
int AsyncFile::Write(const byte* p_buf, int64 offset, int64 length)
{
	return p_afobject->Write(p_buf, offset, length);
}

int64 AsyncFile::Size()
{
	return p_afobject->Size();
}

static std::map <std::string, AsyncFileObject::Ptr> af_objects;
static Mutex mx_af_objects;

int AsyncFileObject::Read(byte* p_buf, int64 offset, int64 length)
{
	MLock lock(mx);
	return broken ? -1 : pread(fd, p_buf, length, offset);
}

int AsyncFileObject::Write(const byte* p_buf, int64 offset, int64 length)
{
	assert(mode & O_RDWR);
	MLock lock(mx);
	return broken ? -1 : pwrite(fd, p_buf, length, offset);
}

bool AsyncFileObject::Attach(AsyncFileObject::Ptr& p_object, const std::string& fname, int m)
{
	MLock lock(mx_af_objects);
	
	Ptr p;
	
	std::map <std::string, AsyncFileObject::Ptr>::iterator it = af_objects.find(fname);
	
	if(it == af_objects.end()) {
		int fd;
		fd = open(fname.c_str(), m);
		if(fd < 0) return false;
	
		if( (m & O_CREAT) && fchmod(fd, S_IRUSR | S_IWUSR) == -1) {
			close(fd); //TODO unlink?
			return false;
		}
		
		p = Ptr(new AsyncFileObject);
		p->fd = fd;
		p->file_name = fname;
		//p->clients = 1;
		p->mode = m;
		af_objects[fname] = p;
		
	}
	else {
		MLock lock2(p->mx);
		p = it->second;
		if((p->mode & O_RDONLY) && (m & O_RDWR)) {
			//Try to expand mode
			MLock lock(p->mx);
			close(p->fd);
			p->fd = open(fname.c_str(), O_RDWR);
			if(p->fd < 0) {
				//Fall back to read only
				p->fd = open(fname.c_str(), O_RDONLY);
				if(p->fd < 0) p->broken = true;
				return false;
			}
			p->mode = O_RDWR;
		}
		//p->clients++;
	}
	
	p_object = p;
	return true;
}

AsyncFileObject::~AsyncFileObject()
{
	std::cout << "DESTROYING ASYNCFILEOBJECT*******************************" << std::endl;
		
	assert(0);
	
}

void AsyncFileObject::Detach(AsyncFileObject::Ptr& p)
{
	std::cout << "DETACH: " << p.use_count() << std::endl;
	if(p) {
		std::map<std::string, AsyncFileObject::Ptr>::iterator it = af_objects.find(p->file_name);
		//assert(it->second.get());
		std::cout << p->file_name << std::endl;
		std::cout << "DETACH2: " << it->second.use_count() << std::endl;
		p.reset();
		std::cout << "DETACH3: " << it->second.use_count() << std::endl;
		if(it->second.unique()) af_objects.erase(it);
	}
}
*/
/*void AsyncFileObject::Close()
{
	if(--clients == 0) {
		
		mx_af_objects.Lock();
		af_objects.erase(file_name);
		mx_af_objects.Unlock();
		
		close(fd);
		
		delete this;
	}
}	
*/

/*void AsyncFile::Validator(void*)
{
	while(true) {
		usleep(100);
		MLock lock(mx_validation);
		if(!validation_requests.empty()) {
			ValidationRequest req = validation_requests.front();
			MLock lock1(req.p_afile->mx);
			assert(req.p_afile->p_tigertree && req.p_afile->p_map);
			
			TigerTree* p_tt = req.p_afile->p_tigertree;
			if(p_tt->IsValidRange(req.p_afile->fd, req.offset, req.length)) 
				req.p_afile->p_map->SetValid(req.offset, req.length);
			else {
				verb.Print("Downloaded range " + itos64(req.offset) + "-" +
						itos64(req.offset + req.length - 1) + 
						" is invalid. Will be redownloaded.");
//				std::cout << "  INVALID" << std::endl;
				req.p_afile->p_map->SetPresent(req.offset, req.length, false);
			}
			req.p_afile->requests--;
			validation_requests.pop_front();
		}
	}
}

bool AsyncFile::StartValidator()
{
	pthread_create(&validator_thread, 0, &AsyncFile::Validator, 0);
	validator_started = true;
	return true;
}
*/
/*AsyncFile* AsyncFile::Attach(const std::string& fname, byte m)
{
	//modes are not fully supported
	
	MLock lock(mx_async_files);
	AsyncFile* p;
	if(async_files.find(fname) == async_files.end()) {
		
		if(m & WRITE) flags = O_RDWR;
		else flags = O_RDONLY;
		if(m & CREATE) flags |= O_CREAT;
		
		int f = open(fname.c_str(), flags);
		
		if(f < 0) return 0;
		if( (m & CREATE) && fchmod(f, S_IRUSR | S_IWUSR) == -1) {
			close(f); //TODO unlink?
			return 0;
		}
		
		p = new AsyncFile;
		p->fd = f;
		p->mode = m;
		p_name = fname;
		async_files[fname] = p;
	}
	
	p = async_files[fname];
	
	if(p->mode | CREATE != m | CREATE) return 0; 
	
	p->clients++;
	
	return p;
}

void AsyncFile::Detach(const std::string& fname)
{
	MLock lock(mx_async_files);
	
	AsyncFile* p = async_files[fname];
	
	p->clients--;
	
	if(p->clients == 0) {
		close(p->fd);
		async_files.erase(p->name);
		delete p;
	}
}*/
/*
void AsyncFile::GetIncompleteRange(int64& offset, int64& length, int64 max)
{
	MLock lock(mx);
	offset = p_map->SeekIncomplete();
	
	for(length = 0; length <= max && !p_map->AtEnd() && !p_map->IsPresent(offset + length); )
		length += p_map->ChunkSize()
}

bool AsyncFile::Open(const std::string& fname, bool part = false, int64 sz = 0)
{
	int flags;
	if(part) flags = O_RDRW;
	else flags = O_RDONLY;
	
	assert(!part && sz == 0);
	if(sz) flags |= O_CREAT;
	
	fd = open(fname.c_str(), flags);
	if(fd < 0) return false;
	fchmod(f, S_IRUSR | S_IWUSR);
	
	if(sz && lseek(fd, 0, SEEK_END) < sz) {
		char ch = 0;
		if(pwrite(f, &ch, 1, sz - 1) <= 0) {
			close(fd);
			return false;
		}
	}
	 
	if(part) {
		p_map = new FileMap;
		if(!p_map->Open(FullMapName(), sz)) {
			close(fd);
			return false;
		}
		
		TigerTree tt;
		if(tt.Open(FullTigerName()))
			SetTigerTree(tt);
	}
	
	return true;
	
}*/


/*bool AsyncFile::IsTigerNeed() 
{
	return p_tigertree == 0;
}

void AsyncFile::Validate(int64 offset, int64 length)
{
	MLock lock(mx);
	assert(p_tigertree);
	
	int64 minimal_range = p_tigertree->MinimalRange();
	int64 right = offset + length;
	if(right % minimal_range)
		right = right - right % minimal_range + minimal_range;
	
	if(right > size) right = size;
	for(int64 i = offset - offset % minimal_range; i < right; i += minimal_range) {
		int64 len = MIN(minimal_range, right - i);
		assert(len>0);
		assert(i + len <= size);
		if(p_map->IsPresent(i, len) && !p_map->IsValid(i, len)) {
			MLock lock1(mx_validation);
			requests++;
			validation_requests.push_back(ValidationRequest(this, i, len));
		}
	}

	
//	std::cout << std::endl;
}
*/
