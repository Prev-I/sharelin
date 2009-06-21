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
#ifndef FILEMAP_H
#define FILEMAP_H
#include "thread.h"
#include "types.h"
#include <vector>

struct file_map_error {};
struct file_map_empty {};

const uint16 CHUNK_SIZE = 16384;

typedef unsigned char ChunkState;

const ChunkState CS_NONE = 		0;
const ChunkState CS_VALID = 		1;
const ChunkState CS_INVALID = 	1 << 1;
const ChunkState CS_ACTIVE = 		1 << 2;
const ChunkState CS_EMPTY	 = 	1 << 3;
const ChunkState CS_FULL = 		1 << 4;

struct Chunk {
	Chunk(uint16 sz = CHUNK_SIZE, ChunkState st = CS_NONE): state(st), size(sz) {}
	ChunkState state;
	uint16 size;
};

/*class FileMapFragment {
protected:
	int cur_chunk;
	int last_chunk;
	uint16 last_chunk_size;
public:
	FileMapFragment(): cur_chunk(0), total_chunks(0), last_chunk_size(0) {}
//	bool Empty() {return (first_chunk == last_chunk) && (last_chunk_size == 0); }
};
*/

class ChunksTree {
	int height;
	int nodes;
	int bottom;
	std::vector <ChunkState> tree;

protected:
	int tiger_height;
	ChunkState Root();
	void UpdateNode(int node, int reverse_height  = 0);
	virtual void OnValidatableChunks(int left, int right) = 0;
	
public:
	void Init(int count);
	void SetState(int nchunk, ChunkState status);
	bool GetRandomChunk(uint& nchunk);
	void Print();
	void Clear();
	void SetTigerHeight(int n);
	ChunksTree();
	int Height();
};

class FileMap: public ChunksTree {
	Mutex mx;
	std::vector <Chunk> chunks;
	uint64 file_size;
	void Clear();

protected:
	void OnValidatableChunks(int left, int right);
	virtual void RequestValidation(uint64 left, uint64 right) = 0;
	void UpdateChunk(int nchunk, ChunkState st);
	void Init();
	bool Save(const std::string& fname);
	bool Load(const std::string& fname);
	void Create(int64 sz);
	bool RandomEmptyRange(uint& first, uint& last);
	bool Empty();
	virtual bool Verified();
	ChunkState TestChunk(int nchunk);
	uint16 ChunkSize(int nchunk);
	bool Has(ChunkState state);
	void Verify();


public:
	const std::vector<Chunk>& Get() const;
	FileMap();
	~FileMap();
	uint CountChunks(ChunkState mask = 0xFF);
	
};

#endif //FILEMAP_H
