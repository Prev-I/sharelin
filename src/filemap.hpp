/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010 Andrey Stroganov <savthe@gmail.com>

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
#include <stdexcept>

struct FileRange
{
	uint64 first_byte;
	uint64 last_byte;
	FileRange(): first_byte(0), last_byte(0) {}
	FileRange(uint64 fb, uint64 lb): first_byte(fb), last_byte(lb) {}
	FileRange(const Range& r): first_byte(r.FirstByte()), last_byte(r.LastByte()) {}
};

struct FilePart: FileRange
{
	typedef unsigned char StatusType;

	FilePart(uint64 fb, uint64 lb, StatusType st): FileRange(fb, lb), status(st) {} 
	FilePart(): status(EMPTY) {}
	uint64 Length() const
	{
		return last_byte - first_byte + 1;
	}

	enum {
		NONE = 0, 
		VALID = 1, 
		INVALID = 1 << 1, 
		ACTIVE = 1 << 2, 
		EMPTY = 1 << 3,
		FULL = 1 << 4,
		VALIDATABLE = 1 << 5
	};

	StatusType status;
};


typedef std::vector<FileRange> FileRangeList;

class FileMap
{
public:
	typedef std::set <FilePart> PartList;
	
	FileMap();
	FileMap(file_offset_t size) { Init(size); }
	void Init(file_offset_t size);
	void SetVerificationSize(uint64 sz);
	
	void SetValid(uint64 offset, uint64 length, bool valid);
	void SetPresent(uint64 offset, uint64 length, bool present);
	bool GetEmptyPart(uint64& offset, uint64& length, uint64 max_length);
	bool GetEmptyPart(uint64& offset, uint64& length, uint64 max_length, const FileRangeList& ranges);
	bool AllowEmptyPart(uint64 offset, uint64 length);
	bool GetForValidation(uint64& offset, uint64& length);
	PartList Get(FilePart::StatusType status = 0xFF);
	uint64 BytesInParts(FilePart::StatusType s);
	FilePart::StatusType Status();
	void Print();
	bool Complete();
	bool Validatable();
	bool NeedSources();

	//temporary adapter
	template <typename T>
	bool GetEmptyPart(Range& range, file_offset_t maxLength, T avBegin, T avEnd)
	{
		FileRangeList lst;
		for(T i = avBegin; i != avEnd; ++i)
			lst.push_back(FileRange(range));
		file_offset_t offset;
		file_offset_t length;
		bool result = GetEmptyPart(offset, length, maxLength, lst);
		range.Set(offset, length);
		return result;
	}

	template <typename InIter>
	void FromBytes(InIter begin, InIter end)
	{
		file_offset_t offset = 0;

		parts_.clear();
		ClearActiveCache();

		while(begin != end)
		{
			FilePart part;
			begin = BytesToVal(begin, end, part.first_byte);
			begin = BytesToVal(begin, end, part.last_byte);
			begin = BytesToVal(begin, end, part.status);
			if(part.first_byte != offset || part.last_byte < part.first_byte) 
				throw std::runtime_error("Bytes range hole");
			offset = part.last_byte + 1;
			parts_.insert(part);
		}
		UpdateFlags();
	}

	template <typename OutIter>
	void ToBytes(OutIter out) const
	{
		for(PartList::const_iterator i = parts_.begin(); i != parts_.end(); ++i)
		{
			out = ValToBytes(out, i->first_byte); 
			out = ValToBytes(out, i->last_byte); 
			out = ValToBytes(out, i->status); 
		}

	}

	std::size_t BytesSize() const { return parts_.size() * (sizeof(file_offset_t) * 2 + sizeof(FilePart::StatusType)); }
	file_offset_t FileSize() const;


private:
	template <typename InIter, typename ValueType>
	InIter BytesToVal(InIter begin, InIter end, ValueType& val)
	{
		std::size_t i = 0;
		val = 0;
		for(i = 0; i < sizeof(val) && begin != end; ++i, ++begin)
			val |= ValueType(*begin) << (8 * i);

		if(i < sizeof(val))
			throw std::runtime_error("Bytes range error");

		return begin;
	}

	template <typename OutIter, typename ValueType>
	OutIter ValToBytes(OutIter out, ValueType val) const
	{
		assert(sizeof(val) > 0);
		std::size_t i = sizeof(val);
		do
		{
			--i;
			*out = char((val >> (i * 8)) & 0xff);
			++out;
		}
		while(i);
		return out;
	}


	typedef std::queue<FilePart> PartsQueue;
	void ClearActiveCache();
	void SetRange(uint64 first, uint64 last, FilePart::StatusType st);
	FilePart::StatusType RangeInfo(uint64 fb, uint64 lb);
	PartList::iterator FindRange(uint64 offset);
	bool Validatable(const FilePart& part);
	void UpdateFlags();
	void UpdateFlags(const FilePart& part);

	PartsQueue activeCache_;
	PartList parts_;
	uint64 versize_;
	FilePart::StatusType status_;	
	bool validatable_;
	bool needSources_;
};

bool operator< (const FileRange& r1, const FileRange& r2);

#endif //FILEMAP_HPP

