/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Andrey Stroganov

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
#include <string>

#include <iostream>
#include <set>
#include <vector>
#include <assert.h>
#include <queue>
#include "thread.h"
#include <boost/shared_ptr.hpp>

typedef unsigned long long int uint64;
typedef unsigned int uint;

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

typedef std::vector<FileRange> FileRangeList;

class FileMap
{
public:
	
	typedef boost::shared_ptr<FileMap> Ptr;
	struct Part: FileRange
	{
		FilePartStatus status;
		Part(uint64 fb, uint64 lb, FilePartStatus st): FileRange(fb, lb), status(st) {}
		Part(): FileRange(0, 0), status(FP_EMPTY) {}
		uint64 Length() const
		{
			return last_byte - first_byte + 1;
		}
	};
	
	typedef std::set <Part> PartList;
	
	FileMap();
	void Init(uint64 size);
	void SetVerificationSize(uint64 sz);
	
	void SetValid(uint64 offset, uint64 length, bool valid);
	void SetPresent(uint64 offset, uint64 length, bool present);
	bool GetEmptyPart(uint64& offset, uint64& length, uint64 max_length);
	bool GetEmptyPart(uint64& offset, uint64& length, uint64 max_length, const FileRangeList& ranges);
	bool AllowEmptyPart(uint64 offset, uint64 length);
	bool GetForValidation(uint64& offset, uint64& length);
	PartList Get(FilePartStatus status = 0xFF);
	void Set(const PartList& ps);
	uint64 BytesInParts(FilePartStatus s);
	FilePartStatus Status();
	void Print();
	bool Complete();
	bool Validatable();
	bool NeedSources();
private:
	typedef std::queue<Part> PartsQueue;
	void ClearActiveCache();
	void SetRange(uint64 first, uint64 last, FilePartStatus st);
	FilePartStatus RangeInfo(uint64 fb, uint64 lb);
	PartList::iterator FindRange(uint64 offset);
	bool Validatable(const Part& part);
	void UpdateFlags();
	void UpdateFlags(const Part& part);

	PartsQueue activeCache_;
	PartList parts_;
	uint64 versize_;
	Mutex mx_;
	FilePartStatus status_;	
	bool validatable_;
	bool needSources_;
};

bool operator< (const FileRange& r1, const FileRange& r2);

#endif //FILEMAP_H

