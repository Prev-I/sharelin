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
#include <algorithm>

namespace fio {

integrity::Type FileMap::status() const
{
	if(status_ == integrity::NONE)
	{
		for(RangesContainer::const_iterator i = ranges_.begin(); i != ranges_.end(); ++i)
			status_ |= i->status();
	}
	return status_;
}

integrity::Type FileMap::status(FileRange r) const
{
	integrity::Type s = integrity::NONE;
	for(RangesContainer::const_iterator i = ranges_.begin(); i != ranges_.end(); ++i)
		if(r.intersects(*i))
			s |= i->status();

	return s;
}

bool FileMap::IsRangeEmpty(FileRange r) const
{
	const integrity::Type s = status(r);
	return s == integrity::EMPTY || s == integrity::INVALID || s == (integrity::EMPTY | integrity::INVALID);
}

FileMap::FileMap()
{
	versize_ = 0;
	status_ = integrity::NONE;
}

/*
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
*/

FileRange FileMap::GetForValidation()
{
	if(versize_ == 0) return FileRange();
	if(ranges_.empty()) return FileRange();
	
	for(RangesContainer::iterator i = ranges_.begin(); i != ranges_.end(); ++i)
	{
		if(i->status() == integrity::FULL)
		{	
			file_offset_t offset = i->first();
			if(offset % versize_) offset += versize_ - offset % versize_;
			assert(offset % versize_ == 0);
			if(offset > i->last()) continue;

			RangesContainer::iterator next = i;
			++next;

			file_offset_t length = (next == ranges_.end() ? i->last() - offset + 1 : versize_);

			if(offset + length - 1 <= i->last())
				return FileRange(offset, length);
		}
	}

	/*

			FileRange range;
			range.Offset(i->First() - i->First() % versize_);
			range.Length(versize_);

			if(range.offset() < i->offset()) 
				range.Offset(range.offset() + versize_);
			if(range.offset() + versize_ - 1 <= i->last()) 
				return range;
			//if(result)
				//std::cout << "give: " << offset << "-" << offset + length - 1 << std::endl;
			//else
				//std::cout << "nothing";
		}
		*/
/*
	Fragment lastRange = *ranges_.rbegin();
	if(lastRange.status() == integrity::FULL && lastRange.length() < versize_)
		return FileRange(lastRange); //BUG here. Range offset is not multiplier of versize_
		*/

	//std::cout << "nothing";
	return FileRange();
}

file_offset_t FileMap::CountBytes(integrity::Type s) const
{
	file_offset_t count = 0;
	for(RangesContainer::const_iterator i = ranges_.begin(); i != ranges_.end(); ++i)
		if(i->status() & s)
			count += i->length();
	return count;
}

void FileMap::Print() const
{
	for(RangesContainer::const_iterator i = ranges_.begin(); i != ranges_.end(); ++i)
	{
		std::cout << "   " << i->first() << "-" << i->last() << ":";
		switch(i->status())
		{
			case integrity::NONE: std::cout << "N"; break;
			case integrity::VALID: std::cout << "V"; break;
			case integrity::INVALID: std::cout << "I"; break;
			case integrity::ACTIVE: std::cout << "A"; break;
			case integrity::EMPTY: std::cout << "E"; break;
			case integrity::FULL: std::cout << "F"; break;
		}
	}
	std::cout << std::endl;
}

FileRange FileMap::GetEmptyRange(file_offset_t max_length) const
{
	//std::cout << "GetEmptyPart: " << std::endl;
	//Show(parts_);
	assert(max_length);
	FileRange range;
	
	std::vector<Fragment> empty_parts;
	//empty_parts.reserve(parts_.size());
	
	for(RangesContainer::const_iterator i = ranges_.begin(); i != ranges_.end(); ++i)
	{
		if(i->status() == integrity::EMPTY || i->status() == integrity::INVALID) 
		{
			if(versize_ && (i->first() % versize_ || (i->last() + 1) % versize_))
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
		std::cout << "no empty parts" << std::endl;
		return FileRange();
	}
	
	FileRange r(empty_parts[rand() % empty_parts.size()]);
	
	//std::cout << "FileMap: vs: " << versize_ << " r: " << part.first_byte << "-" << part.last_byte;
	if(versize_ && r.first() % versize_)
		range = r;
	else if(versize_ && (r.last() + 1) % versize_)
	{
		range.offset(std::max(r.first(), r.last() - r.last() % versize_));
		range.length(r.last() - range.offset() + 1);
	}
	else if(versize_ && r.length() > versize_)
	{
		range.offset(r.first() + versize_ * (rand() % (r.length() / versize_)));
		range.length(r.last() - range.offset() + 1);	
	}
	else
		range = r;
	
	//std::cout << "FOUND RANGE: " << range.First() << "-" << range.last() << std::endl;
	range.length(std::min(range.length(), max_length));
	//std::cout << "NOW RANGE: " << range.First() << "-" << range.last() << std::endl;
	range.length(std::min(max_length - range.offset() % max_length, range.length()));
	//std::cout << "  giving: " << range.First() << "-" << range.last() << std::endl;
	return range;
	//FilePartstatus tmp_st = RangeInfo(offset, offset + length - 1);
	//assert( tmp_st == FP_EMPTY || tmp_st  == FP_INVALID || tmp_st  == (FP_INVALID | FP_EMPTY));
	//SetRange(offset, offset + length - 1, FilePart::ACTIVE);
	
	//return true;
}

void FileMap::Init(file_offset_t size)
{
	ranges_.insert(Fragment(FileRange(0, size), integrity::EMPTY));
}

FileMap::RangesContainer::iterator FileMap::FindRange(file_offset_t offset)
{
	Fragment p;
	p.offset(offset);
	RangesContainer::iterator i = std::lower_bound(ranges_.begin(), ranges_.end(), p);  
	if(i == ranges_.end() || i->offset() > offset)
		--i;
	return i;
}

void FileMap::ModifyRange(FileRange range, integrity::Type st)
{
	if(range.empty()) return;

	if(st & integrity::EMPTY) assert(status(range) == integrity::ACTIVE);
	if(st & integrity::FULL) assert(status(range) == integrity::ACTIVE);
	if(st & integrity::VALID) assert(status(range) == integrity::FULL);
	if(st & integrity::INVALID) assert(status(range) == integrity::FULL);
	if(st & integrity::ACTIVE) 
		assert(status(range) == integrity::EMPTY || status(range) == integrity::INVALID || status(range) == (integrity::EMPTY | integrity::INVALID));

	RangesContainer::iterator it_first = FindRange(range.first());
	RangesContainer::iterator it_last = FindRange(range.last());	
	Fragment first_part = *it_first;
	Fragment last_part = *it_last;

	ranges_.erase(it_first, ++it_last);
	
	if(range.offset() > first_part.offset())
		ranges_.insert(Fragment(first_part.offset(), range.offset() - first_part.offset(), first_part.status()));
	if(range.last() < last_part.last())
		ranges_.insert(Fragment(range.last() + 1, last_part.last()- range.last(), last_part.status()));
	
	it_first = ranges_.insert(Fragment(range, st)).first; 

	if(it_first != ranges_.begin())
		--it_first;

	std::size_t affected_ranges = 3;
	for(RangesContainer::iterator i = it_first; affected_ranges && i != ranges_.end(); --affected_ranges)
	{
		RangesContainer::iterator next = i;
		++next;
		if(next != ranges_.end() && i->last() == next->first() - 1 && i->status() == next->status())
		{
			Fragment part = *i;
			part.set_bound(part.first(), next->last());
			ranges_.erase(i, ++next);
			std::pair<RangesContainer::iterator, bool> result = ranges_.insert(part);
			assert(result.second);
			i = result.first;
		}
		else
			++i;
	}
	status_ = integrity::NONE;
}

void FileMap::FromStream(std::istream& s)
{
	ranges_.clear();

	file_offset_t offset = 0;
	file_offset_t first, last;
	uint status;

	while(s >> first >> last >> status)
	{
		//std::cout << "L: " << first << " " << last << " " << offset << std::endl;
		if(first != offset || last < first) 
			throw std::runtime_error("Bytes range hole");
		ranges_.insert(Fragment(first, last - first + 1, status));
		offset = last + 1;
	}
}

void FileMap::ToStream(std::ostream& s) const
{
	for(RangesContainer::const_iterator i = ranges_.begin(); i != ranges_.end(); ++i)
	{
		integrity::Type t = i->status();
	       	if(t == integrity::ACTIVE) t = integrity::EMPTY;
		//std::cout << "S: " << i->First() << " " << i->last() << std::endl;
		s << i->first() << " " << i->last() << " " << uint(t) << " ";
	}
}

} // namespace fio
