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

extern Verbose verbose;

const int CHUNK_SIZE = 1024;

/*FileMap::FileMap(const std::string& fname, int64 sz)
{
	p_datamap = 0;
	p_validmap = 0;
	map_size = 0;
	pos = 0;
	at_end = false;
	file_name = fname;
	file_size = sz;
	
	if( !( IsFileExists(fname) && Load(fname) && size * 8 * CHUNK_SIZE >= sz ) ) {
		int size_bits = sz / CHUNK_SIZE + (sz % CHUNK_SIZE ? 1 : 0);
		size = size_bits / 8 + (size_bits % 8 ? 1 : 0);
		assert(size);
	
		p_datamap = new byte[size];
		memset(p_datamap, 0, size);
		p_validmap = new byte[size];
		memset(p_validmap, 0, size);
	
		if(size_bits % 8) {
			p_datamap[size - 1] = 0xff << size_bits % 8;
			p_validmap[size - 1] = 0xff << size_bits % 8;
		}
	
		verbose.PrintDev("Creating file map for: " + fname + " sz: " + itos64(sz) + " bits: " +
			itos(size_bits) + " map_size: " + itos(size));

		int f = open(file_name.c_str(), O_CREAT | O_TRUNC);
		if(f < 0) throw FileMapError();
		if(fchmod(f, S_IRUSR | S_IWUSR) == -1) {
			close(f);
			throw FileMapError();
		}
		close(f);
		
		if(!Save()){
			throw FileMapError();
			close(f);
		}
	}
	
	
}
*/

FileMap::FileMap() 
{
	p_datamap = 0;
	p_validmap = 0;
	map_size = 0;
	pos = 0;
	at_end = false;
}

bool FileMap::Empty()
{
	return p_datamap == 0;
}

void FileMap::Init()
{
	assert(p_datamap == 0);
	assert(p_validmap == 0);
	
	int size_bits = file_size / CHUNK_SIZE + (file_size % CHUNK_SIZE ? 1 : 0);
	map_size = size_bits / 8 + (size_bits % 8 ? 1 : 0);
	
	assert(map_size);
	
	p_datamap = new byte[map_size];
	memset(p_datamap, 0, map_size);
	p_validmap = new byte[map_size];
	memset(p_validmap, 0, map_size);
	
	if(size_bits % 8) {
		p_datamap[map_size - 1] = 0xff << size_bits % 8;
		p_validmap[map_size - 1] = 0xff << size_bits % 8;
	}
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
	if(p_datamap) delete[] p_datamap;
	if(p_validmap) delete[] p_validmap;
}

bool FileMap::GetPresentBit(int64 offset /*bits*/)
{
	byte b = p_datamap[offset / 8];
	return b & (1 << (offset % 8));
}

bool FileMap::GetValidBit(int64 offset /*bits*/)
{
	byte b = p_validmap[offset / 8];
	return b & (1 << (offset % 8));
}

bool FileMap::AtEnd()
{
	assert(map_size > 0);
	return pos == map_size * 8;
}

void FileMap::ResetToBegin()
{
	MLock lock(mx);
	pos = 0;
}

bool FileMap::Complete()
{
	if(Empty()) return false;
	
	MLock lock(mx);
	for(int i = 0; i < map_size; i++) if(p_datamap[i] != 0xFF) return false;
	
	return true;
}

bool FileMap::Verified()
{
	if(Empty()) return false;
	
	MLock lock(mx);
	for(int i = 0; i < map_size; i++) if(p_validmap[i] != 0xFF) return false;
	
	return true;
}

bool FileMap::GetUnavailable(int64& offset, int64& length, int64 max_len)
{
	MLock lock(mx);
	
	assert(max_len >= CHUNK_SIZE * 8);
		
	int64 origin_pos = pos;
	while(pos < map_size * 8 && GetPresentBit(pos)) pos++;
	if(pos == map_size * 8) {
		pos = 0;
		while(pos < origin_pos && GetPresentBit(pos)) pos++;
		if(pos == origin_pos) 
			return false;
	}
	
	int64 max_bits = max_len / CHUNK_SIZE;
	
	int64 len_bits = 0;
	
	while( (pos + len_bits < map_size * 8) && (len_bits < max_bits) && !GetPresentBit(pos + len_bits))
		len_bits++;
	
	assert(len_bits);
	
	offset = pos * CHUNK_SIZE;
	
	if((pos + len_bits) * CHUNK_SIZE > file_size) length = file_size - offset;
	else length = len_bits * CHUNK_SIZE;
	
	pos += len_bits;
	
	return true;
}

void FileMap::SetPresentBit(int64 offset /*bit*/, bool bpresent)
{
	//std::cout << "Validating bit: " << offset << std::endl;
	if(bpresent) p_datamap[offset / 8] |= (1 << (offset % 8));
	else p_datamap[offset / 8] &= ~(1 << (offset % 8));
}

void FileMap::SetValidBit(int64 offset /*bit*/)
{
	//std::cout << "Validating bit: " << offset << std::endl;
	p_validmap[offset / 8] |= (1 << (offset % 8));
}

bool FileMap::IsValid(int64 offset, int64 len) 
{
	if(p_validmap == 0) return false;
	int64 i = offset - offset % CHUNK_SIZE;
	for(; i < offset + len; i += CHUNK_SIZE)
		if(!GetValidBit(i / CHUNK_SIZE)) 
			return false;
	return true;
}
bool FileMap::IsPresent(int64 offset, int64 len)
{
	if(p_datamap == 0) return false;
	int64 i = offset - offset % CHUNK_SIZE;
	for(; i < offset + len; i += CHUNK_SIZE)
		if(!GetPresentBit(i / CHUNK_SIZE)) 
			return false;
	return true;
}

void FileMap::SetValid(int64 offset, int64 len)
{
	assert(len > 0);
	
	int64 start = offset / CHUNK_SIZE;
	if(offset % CHUNK_SIZE) start++;
	
	int64 stop = (offset + len) / CHUNK_SIZE;
	if(offset + len == file_size && (offset + len) % CHUNK_SIZE)
		stop++;
	
	for(int64 i = start; i < stop; i++)
		SetValidBit(i);
}
void FileMap::SetPresent(int64 offset, int64 len, bool bpresent)
{
	//std::cout << "VALIDATING: off: " << offset<< "  len: " << len << std::endl;
	//if(offset + len >= file_size) return false;
	//assert(p_datamap);
	//assert(len >= CHUNK_SIZE);
	assert(len > 0);
	int64 start = offset / CHUNK_SIZE;
	if(offset % CHUNK_SIZE) start++;
	
	int64 stop = (offset + len) / CHUNK_SIZE;
	if(offset + len == file_size && (offset + len) % CHUNK_SIZE)
		stop++;
	
	for(int64 i = start; i < stop; i++)
		SetPresentBit(i, bpresent);
	
}

void FileMap::SetToEnd()
{
	MLock lock(mx);
	pos = map_size * 8;
}

int FileMap::CountMissingChunks() 
{
	int count = 0;
	for(int i = 0; i < map_size * 8; i++)
		if(!GetPresentBit(i)) count++;
	return count;
}

int FileMap::GetPos()
{
	return pos;
}

bool FileMap::Save(const std::string& fname)
{
	MLock lock(mx);
	int f = open(fname.c_str(), O_WRONLY | O_CREAT);
	if(f >= 0) {
		fchmod(f, S_IRUSR | S_IWUSR);
		write(f, (char*)&file_size, sizeof(int64));
		write(f, p_datamap, map_size);
		write(f, p_validmap, map_size);
		close(f);
		return true;
	} 
	else return false;
}

/*int FileMap::SizeInBytes()
{
	return size % 8 ? size / 8 + 1 : size / 8;
}
*/

bool FileMap::Load(const std::string& fname)
{
	MLock lock(mx);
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
	verbose.PrintDev("Loaded file map for: " + fname + " size: " + itos(map_size));
	return true;
	
}

int FileMap::Progress()
{
	if(Empty()) return 0;
	
	int64 invalid_size = CountMissingChunks() * CHUNK_SIZE;
	assert(file_size > 0);
	return 100 - int(100 * invalid_size / file_size);
}

int FileMap::Size() const
{
	return map_size;
}
	
const byte* FileMap::GetFileMap() const
{
	return p_datamap;
}

const byte* FileMap::GetValidMap() const
{
	return p_validmap;
}
