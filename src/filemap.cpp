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
#include "filemap.h"
#include <iostream>
#include <sstream>

void FileMap::SetVerificationSize(uint64 sz)
{
	MLock lock(mx_);
	versize_ = sz;
}

FilePartStatus FileMap::Status()
{
	MLock lock(mx_);
	FilePartStatus status = 0;
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		status |= i->status;
	return status;
}

bool operator< (const FileRange& r1, const FileRange& r2)
{
	return r1.first_byte < r2.first_byte;
}

FileMap::FileMap()
{
	versize_ = 0;
}

bool FileMap::Validatable(const FileMap::Part& part)
{
	uint64 firstByte = part.first_byte;
	const uint64 lastByte = part.last_byte;
	const uint64 length = part.Length();
	if(part.status == FP_FULL && versize_)
	{
		firstByte += firstByte % versize_ ? versize_ - firstByte % versize_ : 0;
		assert(firstByte % versize_ == 0);
		return (firstByte + versize_ - 1 <= lastByte) || (firstByte <= lastByte && lastByte == parts_.rbegin()->last_byte);
	}
	else
		return false;
}

bool FileMap::GetForValidation(uint64& offset, uint64& length)
{
	MLock lock(mx_);
//	std::cout << "GetForValidation: " << std::endl;
//	Show(parts_);
	
	if(versize_ == 0)
		return false;
	
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		if(i->status == FP_FULL && i->Length() >= versize_)
		{	
			offset = i->first_byte - i->first_byte % versize_;
			length = versize_;
			if(offset < i->first_byte) 
				offset += versize_;
			bool result = (offset + versize_ - 1) <= i->last_byte; 
			//if(result)
				//std::cout << "give: " << offset << "-" << offset + length - 1 << std::endl;
			//else
				//std::cout << "nothing";
			return result;
		}
	Part last_part = *parts_.rbegin();
	if(last_part.status == FP_FULL && last_part.Length() < versize_)
	{
		offset = last_part.first_byte;
		length = last_part.Length();
		return true;
	}
	//std::cout << "nothing";
	assert(validationWanted_ == false);
	return false;
}

bool FileMap::WantValidation()
{
	MLock lock(mx_);
	return validationWanted_;
}

uint64 FileMap::BytesInParts(FilePartStatus s)
{
	uint64 count = 0;
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		if(i->status & s)
			count += i->Length();
	return count;
}

FileMap::PartList FileMap::Get(FilePartStatus status)
{
	MLock lock(mx_);
	PartList ps;
	//ps.reserve(parts_.size());
	
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		if(i->status & status)
			ps.insert(*i);
	
	return ps;
}

void FileMap::Set(const FileMap::PartList& ps)
{
	MLock lock(mx_);
	parts_ = ps;
}

void FileMap::SetValid(uint64 offset, uint64 length, bool valid)
{
	MLock lock(mx_);
	SetRange(offset, offset + length - 1, valid ? FP_VALID : FP_INVALID);
}

FilePartStatus FileMap::RangeInfo(uint64 fb, uint64 lb)
{
	FilePartStatus st = 0;
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
	{
		if(fb >= i->first_byte && fb <= i->last_byte || lb >= i->first_byte && lb <= i->last_byte || fb <= i->first_byte && lb >= i->last_byte)
		{
			st |= i->status;
//			std::cout << offset << "-" << rb << " overlaps " << i->first_byte << "-" << i->last_byte << std::endl;
//			assert(!"Can't be so"); 
		}
	}
	return st;
}

void FileMap::SetPresent(uint64 offset, uint64 length, bool present)
{
	MLock lock(mx_);
	if(!present)
	{
		if(RangeInfo(offset, offset + length - 1) != FP_ACTIVE)
		{
			Print();
			//std::cout << "Trying to discard: " << offset << "-" << offset + length - 1 << std::endl;
			assert(!"can't be here");
		}
	}
	SetRange(offset, offset + length - 1, present ? FP_FULL : FP_EMPTY);
}

void FileMap::Print()
{
	MLock lock(mx_);
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
	{
		std::cout << "   " << i->first_byte << "-" << i->last_byte << ":";
		switch(i->status)
		{
			case FP_NONE: std::cout << "N"; break;
			case FP_VALID: std::cout << "V"; break;
			case FP_INVALID: std::cout << "I"; break;
			case FP_ACTIVE: std::cout << "A"; break;
			case FP_EMPTY: std::cout << "E"; break;
			case FP_FULL: std::cout << "F"; break;
		}
	}
	std::cout << std::endl;
}

bool FileMap::AllowEmptyPart(uint64 offset, uint64 length)
{
	MLock lock(mx_);
	//std::cout << "AllowEmptyPart: " << offset << "-" << offset + length - 1 << std::endl;
	//Show(parts_);
	FileRange range(offset, offset + length - 1);
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
	{
		if((i->status == FP_EMPTY || i -> status == FP_INVALID) 
				  && range.first_byte >= i->first_byte
				  && range.last_byte <= i->last_byte)
		{
			//std::cout << "ok" << std::endl;
			FilePartStatus tmp_st = RangeInfo(offset, offset + length - 1);
			assert( tmp_st == FP_EMPTY || tmp_st  == FP_INVALID || tmp_st  == (FP_INVALID | FP_EMPTY));
			SetRange(range.first_byte, range.last_byte, FP_ACTIVE);
			return true;
		}  
	}
	//std::cout << "nothing" << std::endl;
	return false;
	
}

bool FileMap::GetEmptyPart(uint64& offset, uint64& length, uint64 max_length, const FileRangeList& ranges)
{
	if(ranges.empty())
		return GetEmptyPart(offset, length, max_length);
	
	MLock lock(mx_);
	//std::cout << "GetEmptyPart(ranges): ";
	for(uint i = 0; i < ranges.size(); ++i)
		//std::cout << ranges[i].first_byte << "-" << ranges[i].last_byte << "   ";
	//std::cout << std::endl;
	//Show(parts_);
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
	{
		if(i->status == FP_EMPTY || i->status == FP_INVALID)
		{
			for(FileRangeList::const_iterator irange = ranges.begin(); irange != ranges.end(); ++irange)
			{
				if( (irange->first_byte < i->first_byte && irange->last_byte >= i->first_byte)
								|| (irange->first_byte <= i->last_byte && irange->last_byte > i->last_byte)
								|| (irange->first_byte >= i->first_byte && irange->last_byte <= i->last_byte) )
				{
					//std::cout << "FileMap: ir: " << irange->first_byte << "-" << irange->last_byte << "   i: " << i->first_byte << "-" << i->last_byte;
					offset = std::max(irange->first_byte, i->first_byte);
					assert(std::min(irange->last_byte, i->last_byte) >= offset);
					length = std::min(irange->last_byte, i->last_byte) - offset + 1;
					length = std::min(max_length, length);
					length = std::min(max_length - offset % max_length, length);
					//std::cout << "   giving: " << offset << "-" << offset + length - 1 << std::endl;
					FilePartStatus tmp_st = RangeInfo(offset, offset + length - 1);
					assert( tmp_st == FP_EMPTY || tmp_st  == FP_INVALID || tmp_st  == (FP_INVALID | FP_EMPTY));
					SetRange(offset, offset + length - 1, FP_ACTIVE);
					return true;
				}
			}
		}
	}
	//std::cout << "nothing" << std::endl;
	return false;
}

bool FileMap::GetEmptyPart(uint64& offset, uint64& length, uint64 max_length)
{
	MLock lock(mx_);
	//std::cout << "GetEmptyPart: " << std::endl;
	//Show(parts_);
	assert(max_length);
	
	std::vector<Part> empty_parts;
	empty_parts.reserve(parts_.size());
	
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
	{
		if(i->status == FP_EMPTY || i->status == FP_INVALID) 
		{
			if(versize_ && (i->first_byte % versize_ || (i->last_byte + 1) % versize_))
			{
				empty_parts.clear();
				empty_parts.push_back(*i);
				break;
			}
			else
				empty_parts.push_back(*i);
		}
	}
	
	if(empty_parts.empty()) 
	{
		//std::cout << "no empty parts" << std::endl;
		return false;
	}
	
	Part part = empty_parts[rand() % empty_parts.size()];
	
	//std::cout << "FileMap: vs: " << versize_ << " r: " << part.first_byte << "-" << part.last_byte;
	if(versize_ && part.first_byte & versize_)
	{
		offset = part.first_byte;
		length = part.Length();
	}
	else if(versize_ && (part.last_byte + 1) % versize_)
	{
		offset = std::max(part.first_byte, part.last_byte - part.last_byte % versize_);
		length = part.last_byte - offset + 1;
	}
	else if(versize_ && part.Length() > versize_)
	{
		offset = part.first_byte + versize_ * (rand() % (part.Length() / versize_));
		length = part.last_byte - offset + 1;	
	}
	else
	{
		offset = part.first_byte;
		length = part.Length();
	}
	
	length = std::min(length, max_length);
	length = std::min(max_length - offset % max_length, length);
	//std::cout << "  giving: " << offset << "-" << offset + length - 1 << std::endl;
	FilePartStatus tmp_st = RangeInfo(offset, offset + length - 1);
	assert( tmp_st == FP_EMPTY || tmp_st  == FP_INVALID || tmp_st  == (FP_INVALID | FP_EMPTY));
	SetRange(offset, offset + length - 1, FP_ACTIVE);
	
	return true;
}

void FileMap::Init(uint64 size)
{
	parts_.insert(Part(0, size - 1, FP_EMPTY));
}

void FileMap::SetRange(uint64 first, uint64 last, FilePartStatus st)
{
	PartList::iterator it_first = parts_.end();
	PartList::iterator it_last = parts_.end();
	
	//TODO optimize
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
	{
		if(first >= i->first_byte && first <= i->last_byte)
			it_first = i;
		
		if(last >= i->first_byte && last <= i->last_byte)
			it_last = i;
	}
	
	assert(it_first != parts_.end() && it_last != parts_.end());
	
	Part first_part = *it_first;
	Part last_part = *it_last;

	parts_.erase(it_first, ++it_last);
	
	if(first > first_part.first_byte)
		parts_.insert(Part(first_part.first_byte, first - 1, first_part.status));
	if(last < last_part.last_byte)
		parts_.insert(Part(last + 1, last_part.last_byte, last_part.status));
	
	parts_.insert(Part(first, last, st));
	
	validationWanted_ = false;
	for(PartList::iterator i = parts_.begin(); i != parts_.end();)
	{
		validationWanted_ |= Validatable(*i);

		PartList::iterator next = i;
		++next;
		if(next != parts_.end() && i->last_byte == next->first_byte - 1 && i->status == next->status)
		{
			Part part = *i;
			part.last_byte = next->last_byte;
			parts_.erase(i, ++next);
			std::pair<PartList::iterator, bool> result = parts_.insert(part);
			assert(result.second);
			i = result.first;
		}
		else
			++i;
	}
}

