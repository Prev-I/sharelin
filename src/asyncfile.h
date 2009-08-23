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

#ifndef ASYNCFILE_H
#define ASYNCFILE_H
#include "thread.h"
#include "types.h"
#include <string>

const int AF_CREATE = 1;
const int AF_READ = 1 << 1;
const int AF_WRITE = 1 << 2;

class AsyncFile;

class AFObject {
	int refs;
	int fd;
	Mutex mx;
	byte mode;
	std::string file_name;
	bool broken;
	
public:
	static bool Attach(AsyncFile* p_afile, const std::string& name, int mode);
	static void Detach(AsyncFile* p_afile);
	bool ChangeMode(int m);
	virtual uint64 Size();
	bool Good();
	virtual int Read(byte* p_buf, int64 offset, int64 length);
	virtual int Write(const byte* p_buf, int64 offset, int64 length);
	int Mode();
	bool Assign(const std::string& name);
	AFObject();
	virtual ~AFObject() {}
};

class AsyncFile {
	friend class AFObject;
	AFObject* p_afobject;
	int64 offset;
public:
	bool Open(const std::string& fname, int m);
	uint64 Size();
	bool Good();
	int Read(byte* p_buf, int64 off, int64 len);
	int Write(const byte* p_buf, int64 off, int64 len);
	int Read(byte* p_buf, int64 len);
	int Write(const byte* p_buf, int64 len);
	int64 Seek(int64 off);
	int64 Seek();
	bool Assign(const std::string& name);
	void Close();
	AsyncFile();
	AsyncFile(const std::string& fname, int m);
	~AsyncFile();
};


//class AsyncFileObject;

#endif //ASYNCFILE_H
