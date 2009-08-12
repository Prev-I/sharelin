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
#include "debug.h"

void FileMap::SetVerificationSize(uint64 sz)
{
	MLock lock(mx_);
	versize_ = sz;
}

bool FileMap::Complete()
{
	MLock lock(mx_);
	return parts_.size() == 1 && (parts_.begin()->status == FP_FULL || parts_.begin()->status == FP_VALID);
}

bool FileMap::Validatable()
{
	MLock lock(mx_);
	return validatable_;
}

FilePartStatus FileMap::Status()
{
	MLock lock(mx_);
	if(status_ == FP_NONE)
	{
		for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		{
			status_ |= i->status;
			if(Validatable(*i))
				status_ |= FP_VALIDATABLE;
		}
	}
	return status_;
}

bool operator< (const FileRange& r1, const FileRange& r2)
{
	return r1.first_byte < r2.first_byte;
}

FileMap::FileMap()
{
	versize_ = 0;
	status_ = FP_NONE;
	validatable_ = false;
}

bool FileMap::Validatable(const FileMap::Part& part)
{
	uint64 firstByte = part.first_byte;
	const uint64 lastByte = part.last_byte;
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
	
	if(versize_ == 0)
		return false;
	
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		if(i->status == FP_FULL && i->Length() >= versize_)
		{	
			offset = i->first_byte - i->first_byte % versize_;
			length = versize_;
			if(offset < i->first_byte) 
				offset += versize_;
			if(offset + versize_ - 1 <= i->last_byte) 
				return true;
			//if(result)
				//std::cout << "give: " << offset << "-" << offset + length - 1 << std::endl;
			//else
				//std::cout << "nothing";
		}
	Part last_part = *parts_.rbegin();
	if(last_part.status == FP_FULL && last_part.Length() < versize_)
	{
		offset = last_part.first_byte;
		length = last_part.Length();
		return true;
	}
	//std::cout << "nothing";
	validatable_ = false;
	return false;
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
	UpdateFlags();
}

void FileMap::UpdateFlags()
{
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		UpdateFlags(*i);
}

void FileMap::UpdateFlags(const FileMap::Part& part)
{
	if(part.status == FP_INVALID || part.status == FP_EMPTY)
		needSources_ = true;
	else if(part.status == FP_FULL)
		validatable_ = Validatable(part);
}	

void FileMap::SetValid(uint64 offset, uint64 length, bool valid)
{
	MLock lock(mx_);
	SetRange(offset, offset + length - 1, valid ? FP_VALID : FP_INVALID);
	UpdateFlags();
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
		ASSERT(RangeInfo(offset, offset + length - 1) == FP_ACTIVE);
		activeCache_.push(Part(offset, offset + length - 1, FP_ACTIVE));
	}
	else 
		SetRange(offset, offset + length - 1, present ? FP_FULL : FP_EMPTY);
}

void FileMap::ClearActiveCache()
{
	while(!activeCache_.empty())
	{
		const Part pr = activeCache_.front();
		SetRange(pr.first_byte, pr.last_byte, FP_EMPTY);
		activeCache_.pop();
	}
}

void FileMap::Print()
{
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
	ClearActiveCache();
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
			//FilePartStatus tmp_st = RangeInfo(offset, offset + length - 1);
			//assert( tmp_st == FP_EMPTY || tmp_st  == FP_INVALID || tmp_st  == (FP_INVALID | FP_EMPTY));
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
	ClearActiveCache();
	//std::cout << "GetEmptyPart(ranges): ";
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
					//FilePartStatus tmp_st = RangeInfo(offset, offset + length - 1);
					//assert( tmp_st == FP_EMPTY || tmp_st  == FP_INVALID || tmp_st  == (FP_INVALID | FP_EMPTY));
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
	
	if(!activeCache_.empty())
	{
		Part pr = activeCache_.front();
		if(pr.Length() <= max_length)
		{
			offset = pr.first_byte;
			length = pr.Length();	
			activeCache_.pop();
			return true;
		}
		else
			ClearActiveCache();	
	}

	std::vector<Part> empty_parts;
	//empty_parts.reserve(parts_.size());
	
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
		needSources_ = false;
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
	//FilePartStatus tmp_st = RangeInfo(offset, offset + length - 1);
	//assert( tmp_st == FP_EMPTY || tmp_st  == FP_INVALID || tmp_st  == (FP_INVALID | FP_EMPTY));
	SetRange(offset, offset + length - 1, FP_ACTIVE);
	
	return true;
}

void FileMap::Init(uint64 size)
{
	parts_.insert(Part(0, size - 1, FP_EMPTY));
	validatable_ = false;
	needSources_ = true;
}

bool FileMap::NeedSources()
{
	MLock lock(mx_);
	return needSources_;
}

FileMap::PartList::iterator FileMap::FindRange(uint64 offset)
{
	Part p;
	p.first_byte = offset;
	PartList::iterator i = std::lower_bound(parts_.begin(), parts_.end(), p);  
	if(i == parts_.end() || i->first_byte > offset)
		--i;
	return i;
}


void FileMap::SetRange(uint64 first, uint64 last, FilePartStatus st)
{
	PartList::iterator it_first = FindRange(first);
	PartList::iterator it_last = FindRange(last);	
	Part first_part = *it_first;
	Part last_part = *it_last;

	parts_.erase(it_first, ++it_last);
	
	if(first > first_part.first_byte)
		parts_.insert(Part(first_part.first_byte, first - 1, first_part.status));
	if(last < last_part.last_byte)
		parts_.insert(Part(last + 1, last_part.last_byte, last_part.status));
	
	it_first = parts_.insert(Part(first, last, st)).first; 

	if(it_first != parts_.begin())
		--it_first;

	size_t affected_ranges = 3;
	for(PartList::iterator i = it_first; affected_ranges && i != parts_.end(); --affected_ranges)
	{
		UpdateFlags(*i);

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

	status_ = FP_NONE;
}

