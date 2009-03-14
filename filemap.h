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
struct FileMapError {};
struct file_map_empty {};
class FileMap {
	friend class Download;
	Mutex mx;
	byte* p_datamap;
	byte* p_validmap;
	int map_size; //in bytes
	int64 file_size;
	//int SizeInBytes();
	inline bool GetPresentBit(int64 offset);
	inline void SetPresentBit(int64 offset /*bit*/, bool bpresent = true);
	inline bool GetValidBit(int64 offset);
	inline void SetValidBit(int64 offset /*bit*/);
	int64 pos;
	bool at_end;
	void Init();

protected:
	bool Save(const std::string& fname);
	void SetPresent(int64 offset, int64 len, bool bpresent = true);
	void SetValid(int64 offset, int64 len);
	bool IsPresent(int64 offset, int64 len);
	bool IsValid(int64 offset, int64 len);
	bool GetUnavailable(int64& offset, int64& length, int64 max_len);
	bool Load(const std::string& fname);
	void Create(int64 sz);
	bool Empty();
	bool AtEnd();
	void ResetToBegin();
	virtual bool Complete();
	virtual bool Verified();
	int GetPos();
	void SetToEnd();


public:
	//FileMap(const std::string& fname, int64 sz);
	FileMap();
	~FileMap();
	//bool GetNextRange(int64& offset, int64& len);
	int CountMissingChunks();
	int Progress();
	int64 ChunkSize() const;
	virtual int Size() const;
	const byte* GetFileMap() const;
	const byte* GetValidMap() const;
};

#endif //FILEMAP_H
