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

class AsyncFile {
	int fd;
	Mutex mx;
	byte mode;
	std::string file_name;
	bool broken;
	int ConvertMode(int m);
	
public:
	static const int CREATE = 1;
	static const int READ = 1 << 1;
	static const int WRITE = 1 << 2;
	
	bool Rename(const std::string& name);
	bool ChangeMode(int m);
	AsyncFile();
	bool Open(const std::string& fname, int m);
	void Close();
	virtual uint64 Size();
	bool Good();
	virtual int Read(byte* p_buf, int64 offset, int64 length);
	virtual int Write(const byte* p_buf, int64 offset, int64 length);
	int Mode();
	virtual ~AsyncFile();
};
//class AsyncFileObject;

#endif //ASYNCFILE_H
