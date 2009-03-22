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
#ifndef PARTIALFILE_H
#define PARTIALFILE_H

#include "asyncfile.h"
#include "thread.h"
#include "filemap.h"
#include <boost/shared_ptr.hpp>
#include <fcntl.h>
#include "tigertree.h"

class Download;
class PartialFile;

struct PartialFileError {};

class FileFragment: public FileMapFragment {
	PartialFile* p_file;
	byte* data;
	int data_offset;
public:
	FileFragment();
	~FileFragment();
	bool GetRange(uint64& offset, int length);
	int Write(const byte* p_buf, int len);
	
};

FileFragment::FileFragment()
{
	p_file = 0;
	data = new byte[CHUNK_SIZE];
	data_offset = 0;
}

int FileFragment::Write(const byte* p_buf, int len)
{
/*	while(len > 0 && cur_chunk <= last_chunk) {
		int size = cur_chunk == last_chunk ? last_chunk_size : CHUNK_SIZE;
		int space_left = size - data_offset;
		int put_len = MIN(len, space_left);
		assert(put_len);
		memcpy(data + data_offset, p_buf, put_len);
		len -= put_len;
	}*/
}

class PartialFile: protected AsyncFile, public virtual FileMap
{
	friend class PFThread;
	TigerTree tiger;
	bool complete;
	void Validate(int64 offset, int64 length);
	Mutex mx;
	void OnRequestCompleted();
	int requests;
	std::string file_name;
	inline std::string InfPathName();
	bool SaveMap();
	int64 size;
	bool moving;
	
public:
	typedef boost::shared_ptr<PartialFile> Ptr;
	
	bool Create(const std::string& fname, int64 sz);
	bool Open(const std::string& fname, int mode);
	int Write(const byte* p_buf, int64 offset, int64 length, int64 total);
	void Close();
	PartialFile();
	bool SetSize(int64 sz);
	PartialFile(const std::string& fname, int64 sz = 0);
	//bool SetSize(int64 sz);
	int64 Size();
	bool Verified();
	bool NeedTigerTree();
	void SetTigerTree(const TigerTree& tiger);
	bool GetUnavailable(int64& offset, int64& length, int64 max_len);
	static void RequestMove(const std::string& from, const std::string& to, Download* p_handler);
	int MinimalRange() const;
	void Move(const std::string& name);
	bool Moving();
	
};

#endif //PARTIALFILE_H
