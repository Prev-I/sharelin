/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010 Andrey Stroganov <wieldar@gmail.com>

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

#ifndef FILEMAP_HPP
#define FILEMAP_HPP
#include "types.hpp"
#include <vector>
#include <set>
#include <assert.h>
#include <queue>


typedef unsigned char FilePartStatus;
const FilePartStatus FP_NONE = 		0;
const FilePartStatus FP_VALID = 		1;
const FilePartStatus FP_INVALID = 	1 << 1;
const FilePartStatus FP_ACTIVE = 	1 << 2;
const FilePartStatus FP_EMPTY	 = 	1 << 3;
const FilePartStatus FP_FULL = 	1 << 4;
const FilePartStatus FP_VALIDATABLE = 1 << 5;

struct FileRange
{
	uint64 first_byte;
	uint64 last_byte;
	FileRange(): first_byte(0), last_byte(0) {}
	FileRange(uint64 fb, uint64 lb): first_byte(fb), last_byte(lb) {}
};

struct FilePart: FileRange
{
	FilePart(uint64 fb, uint64 lb, StatusType st): FileRange(fb, lb), status(st) {} 
	FilePart(): status(EMPTY) {}
	uint64 Length() const
	{
		return last_byte - first_byte + 1;
	}

	typedef unsigned char StatusType;
	enum {
		NONE = 0, 
		VALID = 1, 
		INVALID = 1 << 1, 
		ACTIVE = 1 << 2, 
		EMPTY = 1 << 3,
		FULL = 1 << 4,
		VALIDATABLE = 1 << 5
	};
};


typedef std::vector<FileRange> FileRangeList;

class FileMap
{
public:
	typedef std::set <FilePart> PartList;
	
	FileMap();
	void Init(uint64 size);
	void SetVerificationSize(uint64 sz);
	
	void SetValid(uint64 offset, uint64 length, bool valid);
	void SetPresent(uint64 offset, uint64 length, bool present);
	bool GetEmptyPart(uint64& offset, uint64& length, uint64 max_length);
	bool GetEmptyPart(uint64& offset, uint64& length, uint64 max_length, const FileRangeList& ranges);
	bool AllowEmptyPart(uint64 offset, uint64 length);
	bool GetForValidation(uint64& offset, uint64& length);
	PartList Get(FilePart::StatusType status = 0xFF);
	void Set(const PartList& ps);
	uint64 BytesInParts(FilePart::StatusType s);
	FilePart::StatusType Status();
	void Print();
	bool Complete();
	bool Validatable();
	bool NeedSources();
private:
	typedef std::queue<FilePart> PartsQueue;
	void ClearActiveCache();
	void SetRange(uint64 first, uint64 last, FilePartStatus st);
	FilePart::StatusType RangeInfo(uint64 fb, uint64 lb);
	PartList::iterator FindRange(uint64 offset);
	bool Validatable(const Part& part);
	void UpdateFlags();
	void UpdateFlags(const Part& part);

	PartsQueue activeCache_;
	PartList parts_;
	uint64 versize_;
	Mutex mx_;
	FilePart::StatusType status_;	
	bool validatable_;
	bool needSources_;
};

bool operator< (const FileRange& r1, const FileRange& r2);

#endif //FILEMAP_HPP

