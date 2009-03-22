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
#include "filemap.h"
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include "verbose.h"
#include "misc.h"
#include <math.h>

class ChunksTree {
	int height;
	int nodes;
	int bottom;
	int tiger_last;
	std::vector <ChunkState> tree;

public:
	void Init(int count);
	void SetState(int nchunk, ChunkState status);
	void UpdateNode(int node);
	bool GetRandomChunk(int& nchunk);
	void Print();
	void SetTigerDepth(int n);
	ChunkState Root();
};

ChunkState ChunksTree::Root()
{
	return tree[0];
}

void ChunksTree::SetTigerDepth(int n)
{
	tiger_last = pow(2, n);
}

void ChunksTree::Print() {
	for(int i = 0; i < tree.size(); i++) {
		ChunkState c = tree[i];
		if(c == 0) continue;
		std::cout << i << ":";
		if(2*i+1 < tree.size() && tree[2*i+1])
			std::cout << 2*i+1 << ":";
		if(2*i+2 < tree.size() && tree[2*i+2])
			std::cout << 2*i+2 << ":";
		if(c & CS_VALID) std::cout << "V";
		if(c & CS_INVALID) std::cout << "I";
		if(c & CS_ACTIVE) std::cout << "A";
		if(c & CS_EMPTY) std::cout << "E";
		if(c & CS_FULL) std::cout << "F";
		std::cout << " ";
		
	}
}

void ChunksTree::Init(int count) 
{
	height = 1;
	for(int i = 1; i < count; i *= 2 ) height++; 
	
	nodes = 0;
	for(int i = 1, j = 1; i <= height; i++, j *= 2) nodes += j;
	
	bottom = nodes / 2;//nodes % 2 ? (nodes + 1) / 2 : nodes / 2;
	
	tree.resize(nodes);
	
	for(int i = 0; i < nodes; i++) tree[i] = CS_NONE;
}

void ChunksTree::SetState(int nchunk, ChunkState status)
{
	tree[bottom + nchunk] = status;
	UpdateNode((bottom + nchunk - 1) / 2);
}

void ChunksTree::UpdateNode(int node)
{
	ChunkState c1 = tree[2*node + 1];
	ChunkState c2 = tree[2*node + 2];
	ChunkState st = c1 | c2;
	
	//Drop NEEDVALIDATION if insufficient chunks to validate
	if(node > tiger_last && ( (c1 & CS_FULL) && (c2 & CS_FULL) == 0)) 
		st &= ~CS_FULL;
	
	tree[node] = st;
	
	if(node) UpdateNode((node - 1) / 2);
}

bool ChunksTree::GetRandomChunk(int& nchunk)
{
	int empty_mask = CS_EMPTY | CS_INVALID;
	
	if(tree[0] & empty_mask) {
		int node = 0;
		while(node < bottom) {
			if((tree[2*node + 1] & empty_mask) && (tree[2*node + 2] & empty_mask)) 
				node = 2*node + 1 + rand()%2;
			else node = 2*node + (tree[2*node + 1] & empty_mask ? 1 : 2);
		}
		nchunk = node - bottom;
		std::cout << nchunk << std::endl;
		return true;
	}
	else {
		std::cout << "No random chunk" << std::endl;
		return false;
	}
}

FileMap::FileMap() 
{
	p_tree = new ChunksTree;
}

bool FileMap::Empty()
{
	return chunks.empty();
}

void FileMap::Init()
{
	chunks.resize(file_size / CHUNK_SIZE);
	if(file_size % CHUNK_SIZE) chunks.push_back(Chunk(file_size % CHUNK_SIZE));

	p_tree->Init(chunks.size());
	for(int i = 0; i < chunks.size(); i++) 
		UpdateChunk(i, CS_EMPTY);

}
void FileMap::Create(int64 sz)
{
	file_size = sz;
	Init();
//	verbose.PrintDev("Creating file map for: " + fname + " size: " + itos(sz) + " bits: " +
//			itos(size_bits) + " map_size: " + itos(map_size));

}

int64 FileMap::ChunkSize() const
{
	return CHUNK_SIZE;
}

FileMap::~FileMap()
{
	delete p_tree;
}

bool FileMap::Complete()
{
	return p_tree->Root() & (CS_EMPTY | CS_INVALID | CS_ACTIVE) == 0;
}

bool FileMap::Verified()
{
	return p_tree->Root() & CS_VALID;
}

bool FileMap::GetUnavailable(int64& offset, int64& length, int64 max_len)
{
	int nchunk;
	
	if(!p_tree->GetRandomChunk(nchunk)) return false;
	
	offset = nchunk * CHUNK_SIZE;
	length = 0;
	for(int j = 0; nchunk + j < chunks.size() && length <= max_len; j++) {
		//chunks[i + j].state = CS_ACTIVE;
		length += chunks[nchunk + j].size;
	}

	return length;
}

bool FileMap::IsValid(int64 offset, int64 len) 
{
	for(int i = offset / CHUNK_SIZE; i < (offset + len) / CHUNK_SIZE; i++)
		if(chunks[i].state != CS_VALID)
			return false;
	return true;
}
bool FileMap::IsPresent(int64 offset, int64 len)
{
	for(int i = offset / CHUNK_SIZE; i < (offset + len) / CHUNK_SIZE; i++)
		if(chunks[i].state != CS_FULL)
			return false;
	return true;
}

void FileMap::SetValid(int64 offset, int64 len)
{
	int i = offset / CHUNK_SIZE;
	if(offset % CHUNK_SIZE) i++;
	while(len > 0) {
		UpdateChunk(i, CS_VALID);
		len -= chunks[i].size;
		i++;
	}
	
}

void FileMap::UpdateChunk(int nchunk, ChunkState st)
{
	chunks[nchunk].state = st;
	p_tree->SetState(nchunk, st);
}

void FileMap::SetPresent(int64 offset, int64 len, bool bpresent)
{
	ChunkState st = bpresent ? CS_FULL : CS_EMPTY;
	int i = offset / CHUNK_SIZE;
	if(offset % CHUNK_SIZE) i++;
	while(len > 0) {
		UpdateChunk(i, st);
		len -= chunks[i].size;
		i++;
	}
}

/*void FileMap::SetToEnd()
{
	MLock lock(mx);
	pos = map_size * 8;
}*/

int FileMap::CountMissingChunks() 
{
	int count = 0;
	for(int i = 0; i < chunks.size(); i++)
		if(chunks[i].state == CS_EMPTY)
			++count;
	return count;
}

/*int FileMap::GetPos()
{
	return pos;
}*/

bool FileMap::Save(const std::string& fname)
{
	return true;
/*	MLock lock(mx);
	int f = open(fname.c_str(), O_WRONLY | O_CREAT);
	if(f >= 0) {
		fchmod(f, S_IRUSR | S_IWUSR);
		write(f, (char*)&file_size, sizeof(int64));
		write(f, p_datamap, map_size);
		write(f, p_validmap, map_size);
		close(f);
		return true;
	} 
	else return false;*/
}

/*int FileMap::SizeInBytes()
{
	return size % 8 ? size / 8 + 1 : size / 8;
}
*/

bool FileMap::Load(const std::string& fname)
{
	return true;
/*	MLock lock(mx);
	assert(p_datamap == 0);
	int f = open(fname.c_str(), O_RDONLY);
	if(f < 0) return false;
	read(f, (char*)&file_size, sizeof(int64));
	Init();
//	size = lseek(f, 0, SEEK_END) / 2;
	//assert(size > 0);
	//p_datamap = new byte[size];
	//p_validmap = new byte[size];
	
	//lseek(f, 0, SEEK_SET);
	read(f, p_datamap, map_size);
	read(f, p_validmap, map_size);
	close(f);
	verb.dev << "Loaded file map for: " << fname << " size: " << itos(map_size) << verb.flush;
	return true;
	*/
	
}

int FileMap::Progress()
{
	if(Empty()) return 0;
	
	int64 invalid_size = CountMissingChunks() * CHUNK_SIZE;
	assert(file_size > 0);
	return 100 - int(100 * invalid_size / file_size);
}

//int FileMap::Size() const
//{
//	return map_size;
//}
	
const std::vector<Chunk>& FileMap::Get() const
{
	return chunks;
}

