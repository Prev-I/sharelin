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
#include <set>

class Download;
class PartialFile;

struct PartialFileError {};

class FileFragment: public NonCopyable {
	friend class PartialFile;
	int first_chunk;
	int current_chunk;
	int last_chunk;
	uint16 last_chunk_size;
	int data_offset;
	int skip;
	
	PartialFile* p_file;
	byte* data;
	int WriteBuffer(const byte* p_buf, int len);
	void Reset();
	
public:
	std::map <uint64, uint64> ranges;
	FileFragment();
	~FileFragment();
	//void GetRange(uint64& offset, int& length);
	bool ForceRange(uint64 left, uint64 right);
	uint64 Offset();
	uint64 Length();
	bool Write(const byte* p_buf, int len);
	void Cancel();
	void Set(PartialFile* p_file_, int first_chunk_, int last_chunk_, uint16 last_chunk_size_, int skip_);
	
};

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
	void RequestValidation(uint64 left, uint64 right);
	void OnValidationResult(uint64 offset, uint64 length, bool result);
	int chunks_save;
	
public:
	typedef boost::shared_ptr<PartialFile> Ptr;
	bool ForceRange(FileFragment* p_fragment, uint64 left, uint64 right);
	int ChunksRange(uint64 left, uint64 right, int& first_chunk, int& last_chunk);
	
	bool Create(const std::string& fname, int64 sz);
	bool Open(const std::string& fname, int mode);
	int Write(const byte* p_buf, int64 offset, int64 length, int64 total);
	void Close();
	PartialFile();
	bool SetSize(int64 sz);
	void OnChunk(int nchunk, const byte* data);
	PartialFile(const std::string& fname, int64 sz = 0);
	//bool SetSize(int64 sz);
	int64 Size();
	bool Verified();
	bool NeedTigerTree();
	void SetTigerTree(const TigerTree& tiger);
	bool GetUnavailable(int64& offset, int64& length, int64 max_len);
	void CancelFragment(FileFragment* p);
	bool RequestEmptyFragment(FileFragment& fragment);
//	FileFragment::Ptr EmptyFragment();
	bool NeedDownloaders();
	static void RequestMove(const std::string& from, const std::string& to, Download* p_handler);
	int MinimalRange() const;
	void Move(const std::string& name);
	bool Moving();
	
};

#endif //PARTIALFILE_H
