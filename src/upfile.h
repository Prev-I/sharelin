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

#ifndef UPFILE_H
#define UPFILE_H
#include <string>
#include "types.h"
struct FileDescriptor
{
	int fd;
	int64 size;
	int count;
};

class UpFile {
	static bool CreateFD(UpFile* p);
	static void CloseFD(UpFile* p);
	int fd;
	int64 size;
	int64 left;
	int64 right;
	int64 pos;
	std::string file_name;
	bool opened;

public:
	bool IsClosed() const;
	std::string Name() const;
	int Get(char* buf, int64 len);
	bool Open(const std::string& fname);
	void Close();
	void Set(int64 l, int64 r);
	int64 Size() const;
	bool EndOfRange() const;
	void Tic();
	~UpFile();
	UpFile();
};

#endif //UPFILE_H
