/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#include "filemap.hpp"
#include <iostream>

void FileMap::SetVerificationSize(uint64 sz)
{
	versize_ = sz;
}

bool FileMap::Complete()
{
	return parts_.size() == 1 && (parts_.begin()->status == FilePart::FULL || parts_.begin()->status == FilePart::VALID);
}

file_offset_t FileMap::FileSize() const
{
	return parts_.empty() ? 0 : parts_.rbegin()->last_byte + 1;
}

bool FileMap::Validatable()
{
	return validatable_;
}

FilePart::StatusType FileMap::Status()
{
	if(status_ == FilePart::NONE)
	{
		for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		{
			status_ |= i->status;
			if(Validatable(*i))
				status_ |= FilePart::VALIDATABLE;
		}
	}
	return status_;
}

bool Intersects(file_offset_t offset1, file_offset_t length1, file_offset_t offset2, file_offset_t lengtht2)
{
	return !( offset1 + length1 <= offset2 || offset1 >= offset2 + length2 );
}

FilePart::StatusType FileMap::Status(Range r)
{
	FilePart::StatusType s = NONE;
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
	{
		if(Intersects(r.Offset(), r.Length(), i->Offset(), i->Length()))
			s |= i->status;
		if(Validatable(*i))
			s_ |= FilePart::VALIDATABLE;
	}

	return s;
}


bool operator< (const FileRange& r1, const FileRange& r2)
{
	return r1.first_byte < r2.first_byte;
}

FileMap::FileMap()
{
	versize_ = 0;
	status_ = FilePart::NONE;
	validatable_ = false;
}

bool FileMap::Validatable(const FilePart& part)
{
	uint64 firstByte = part.first_byte;
	const uint64 lastByte = part.last_byte;
	if(part.status == FilePart::FULL && versize_)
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
	if(versize_ == 0)
		return false;
	
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		if(i->status == FilePart::FULL && i->Length() >= versize_)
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
	FilePart last_part = *parts_.rbegin();
	if(last_part.status == FilePart::FULL && last_part.Length() < versize_)
	{
		offset = last_part.first_byte;
		length = last_part.Length();
		return true;
	}
	//std::cout << "nothing";
	validatable_ = false;
	return false;
}

uint64 FileMap::BytesInParts(FilePart::StatusType s)
{
	uint64 count = 0;
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		if(i->status & s)
			count += i->Length();
	return count;
}

FileMap::PartList FileMap::Get(FilePart::StatusType status)
{
	PartList ps;
	//ps.reserve(parts_.size());
	
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		if(i->status & status)
			ps.insert(*i);
	
	return ps;
}

void FileMap::UpdateFlags()
{
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
		UpdateFlags(*i);
}

void FileMap::UpdateFlags(const FilePart& part)
{
	if(part.status == FilePart::INVALID || part.status == FilePart::EMPTY)
		needSources_ = true;
	else if(part.status == FilePart::FULL)
		validatable_ = Validatable(part);
}	

void FileMap::SetValid(uint64 offset, uint64 length, bool valid)
{
	SetRange(offset, offset + length - 1, valid ? FilePart::VALID : FilePart::INVALID);
	UpdateFlags();
}

FilePart::StatusType FileMap::RangeInfo(uint64 fb, uint64 lb)
{
	FilePart::StatusType st = 0;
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
	if(!present)
	{
		assert(RangeInfo(offset, offset + length - 1) == FilePart::ACTIVE);
		activeCache_.push(FilePart(offset, offset + length - 1, FilePart::ACTIVE));
	}
	else 
		SetRange(offset, offset + length - 1, present ? FilePart::FULL : FilePart::EMPTY);
}

void FileMap::ClearActiveCache()
{
	while(!activeCache_.empty())
	{
		const FilePart pr = activeCache_.front();
		SetRange(pr.first_byte, pr.last_byte, FilePart::EMPTY);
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
			case FilePart::NONE: std::cout << "N"; break;
			case FilePart::VALID: std::cout << "V"; break;
			case FilePart::INVALID: std::cout << "I"; break;
			case FilePart::ACTIVE: std::cout << "A"; break;
			case FilePart::EMPTY: std::cout << "E"; break;
			case FilePart::FULL: std::cout << "F"; break;
		}
	}
	std::cout << std::endl;
}

bool FileMap::AllowEmptyPart(uint64 offset, uint64 length)
{
	ClearActiveCache();
	//std::cout << "AllowEmptyPart: " << offset << "-" << offset + length - 1 << std::endl;
	//Show(parts_);
	FileRange range(offset, offset + length - 1);
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
	{
		if((i->status == FilePart::EMPTY || i -> status == FilePart::INVALID) 
				  && range.first_byte >= i->first_byte
				  && range.last_byte <= i->last_byte)
		{
			//std::cout << "ok" << std::endl;
			//FilePartStatus tmp_st = RangeInfo(offset, offset + length - 1);
			//assert( tmp_st == FP_EMPTY || tmp_st  == FP_INVALID || tmp_st  == (FP_INVALID | FP_EMPTY));
			SetRange(range.first_byte, range.last_byte, FilePart::ACTIVE);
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
	
	ClearActiveCache();
	//std::cout << "GetEmptyPart(ranges): ";
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
	{
		if(i->status == FilePart::EMPTY || i->status == FilePart::INVALID)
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
					SetRange(offset, offset + length - 1, FilePart::ACTIVE);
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
	//std::cout << "GetEmptyPart: " << std::endl;
	//Show(parts_);
	assert(max_length);
	
	if(!activeCache_.empty())
	{
		FilePart pr = activeCache_.front();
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

	std::vector<FilePart> empty_parts;
	//empty_parts.reserve(parts_.size());
	
	for(PartList::iterator i = parts_.begin(); i != parts_.end(); ++i)
	{
		if(i->status == FilePart::EMPTY || i->status == FilePart::INVALID) 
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
	
	FilePart part = empty_parts[rand() % empty_parts.size()];
	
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
	SetRange(offset, offset + length - 1, FilePart::ACTIVE);
	
	return true;
}

void FileMap::Init(uint64 size)
{
	parts_.insert(FilePart(0, size - 1, FilePart::EMPTY));
	validatable_ = false;
	needSources_ = true;
}

bool FileMap::NeedSources()
{
	return needSources_;
}

FileMap::PartList::iterator FileMap::FindRange(uint64 offset)
{
	FilePart p;
	p.first_byte = offset;
	PartList::iterator i = std::lower_bound(parts_.begin(), parts_.end(), p);  
	if(i == parts_.end() || i->first_byte > offset)
		--i;
	return i;
}

void FileMap::SetRange(uint64 first, uint64 last, FilePart::StatusType st)
{
	PartList::iterator it_first = FindRange(first);
	PartList::iterator it_last = FindRange(last);	
	FilePart first_part = *it_first;
	FilePart last_part = *it_last;

	parts_.erase(it_first, ++it_last);
	
	if(first > first_part.first_byte)
		parts_.insert(FilePart(first_part.first_byte, first - 1, first_part.status));
	if(last < last_part.last_byte)
		parts_.insert(FilePart(last + 1, last_part.last_byte, last_part.status));
	
	it_first = parts_.insert(FilePart(first, last, st)).first; 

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
			FilePart part = *i;
			part.last_byte = next->last_byte;
			parts_.erase(i, ++next);
			std::pair<PartList::iterator, bool> result = parts_.insert(part);
			assert(result.second);
			i = result.first;
		}
		else
			++i;
	}

	status_ = FilePart::NONE;
}

void FileMap::FromStream(std::istream& s)
{
	file_offset_t offset = 0;
	FilePart part;

	parts_.clear();
	ClearActiveCache();

	uint status;
	while(s >> part.first_byte >> part.last_byte >> status)
	{
		part.status = status;
		if(part.first_byte != offset || part.last_byte < part.first_byte) 
			throw std::runtime_error("Bytes range hole");
		offset = part.last_byte + 1;
		parts_.insert(part);
	}

	UpdateFlags();
}

void FileMap::ToStream(std::ostream& s)
{
	for(PartList::const_iterator i = parts_.begin(); i != parts_.end(); ++i)
		s << i->first_byte << " " << i->last_byte << " " << uint(i->status);
}

