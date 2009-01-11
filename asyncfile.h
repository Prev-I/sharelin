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

class AsyncFileObject;

class AsyncFile {
	friend class AsyncFileObject;
	AsyncFileObject* p_afobject;
	Mutex mx;
	std::string name;
	byte mode;
	int64 position;
	
public:
	
	static const byte READ = 1;
	static const byte WRITE = 1 << 1;
	static const byte CREATE = 1 << 2;
	AsyncFile();
	virtual bool Open(const std::string& fname, byte m);
	virtual void Close();
	virtual int Read(byte* p_buf, int64 offset, int64 length);
	virtual int Write(const byte* p_buf, int64 offset, int64 length);
	virtual int64 Size();
	
};

#endif //ASYNCFILE_H
