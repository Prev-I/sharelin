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
#include <map>
#include "hashes.h"

class Download;
class PartialFile;

struct PartialFileError {};
struct pf_size_unknown {};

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
	bool ForceRange(uint64 left, uint64 right);
	uint64 Offset();
	uint64 Length();
	bool Write(const byte* p_buf, int len);
	void Cancel();
	void Set(PartialFile* p_file_, int first_chunk_, int last_chunk_, uint16 last_chunk_size_, int skip_);
	
};

class PartialFile: protected AsyncFile, public virtual FileMap
{
	friend class PFRequestTigerTreeValidation;
	friend class PFRequestMove;
	friend class PFRequestHashValidation;
	friend class PFThread;
	TigerTree tiger;
	Mutex mx;
	int requests;
	std::string file_name;
	bool moving;
	int chunks_save;
	
	inline std::string InfPathName();
	bool SaveMap();
	int ChunksRange(uint64 left, uint64 right, uint& first_chunk, uint& last_chunk);
	void RequestValidation(uint64 left, uint64 right);
	void OnValidationResult(uint64 offset, uint64 length, bool result);
	
	
public:
	enum {UNKNOWN, VALID, INVALID, INCOMPLETE};
	bool ForceRange(FileFragment* p_fragment, uint64 left, uint64 right);
	uint64 Size();
	bool Create(const std::string& fname, uint64 sz);
	bool Open(const std::string& fname, int mode);
	void Close();
	PartialFile();
	bool SetSize(uint64 sz);
	bool OnChunk(uint nchunk, const byte* data);
	PartialFile(const std::string& fname, uint64 sz = 0);
	//bool SetSize(int64 sz);
	bool Verified();
	bool NeedTigerTree();
	void SetTigerTree(const TigerTree& tiger);
	void CancelFragment(FileFragment* p);
	bool RequestEmptyFragment(FileFragment& fragment);
	bool NeedDownloaders();
	static void RequestMove(const std::string& from, const std::string& to, Download* p_handler);
	int MinimalRange() const;
	void Move(const std::string& name);
	bool Moving();
	int CountChunks(ChunkState mask = 0xFF); //Thread safe
	std::vector<Chunk> GetChunks();
	bool Busy() const;
	int Consistency();
	void Validate(const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::MD5& md5, const Hashes::ED2K& ed2k);
	std::string FullName();

	
};

#endif //PARTIALFILE_H
