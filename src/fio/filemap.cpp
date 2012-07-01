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

#include <iostream>

#include "filemap.hpp"

namespace fio {

integrity_t FileMap::status() const
{
	integrity_t s = 0;

	for(Map::iterator i = map_.begin(); i != map_.end(); ++i)
		s |= i->status();

	return s;
}

integrity_t FileMap::status(const ByteRange& r) const
{
	integrity_t s = 0;

	for(Map::iterator i = map_.begin(); i != map_.end(); ++i)
		if(r.intersects(*i))
			s |= i->status();

	return s;
}


/*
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
*/

void FileMap::init(file_offset_t size)
{
	if(!map_.empty())
		throw std::runtime_error("map is not empty");

	map_.add(Fragment(ByteRange(0, size), integrity::EMPTY));

	file_size_ = size;
}

void FileMap::modify(const ByteRange& range, integrity_t st)
{
	if(map_.empty())
		throw std::runtime_error("map is empty");

	assert(range.last() < file_size_);

	debug_validate_change(range, st);

	map_.add(Fragment(range, st));
}

void FileMap::from_stream(std::istream& s)
{
	file_offset_t offset = 0;
	file_offset_t first, last;
	uint status;

	while(s >> first >> last >> status)
	{
		//std::cout << "L: " << first << " " << last << " " << offset << std::endl;
		if(first != offset || last < first) 
			throw std::runtime_error("Bytes range hole");
		map_.add(Fragment(first, last - first + 1, status));
		offset = last + 1;
	}
	file_size_ = offset;
}

void FileMap::to_stream(std::ostream& s) const
{
	for(Map::iterator i = map_.begin(); i != map_.end(); ++i)
	{
		integrity_t t = i->status();
	       	if(t == integrity::WRITE) t = integrity::EMPTY;
		//std::cout << "S: " << i->First() << " " << i->last() << std::endl;
		s << i->first() << " " << i->last() << " " << uint(t) << " ";
	}
}

void FileMap::debug_validate_change(const ByteRange& r, integrity_t to)
{
	const integrity_t from = status(r);
	bool b = true;
	if(to & integrity::EMPTY) b = (from == integrity::WRITE);
	else if(to & integrity::FULL) b = (from == integrity::WRITE);
	else if(to & integrity::VALID) b = (from == integrity::FULL);
	else if(to & integrity::INVALID) b = (from == integrity::FULL);
	else if (to & integrity::WRITE) 
		b = (from == integrity::EMPTY || from == integrity::INVALID || from == (integrity::EMPTY | integrity::INVALID));
	else b = true;

	if(b) return;

	std::cout << "File map error. Range change illegal" << std::endl;
	print();
	std::cout << "changing range " << r.first() << '-' << r.last() << " from " 
		<< integrity::to_string(from) << " to " << integrity::to_string(to) << std::endl;
	assert(!"can't continue");
}

void FileMap::print() const
{
	std::cout << "Map dump:" << std::endl;
	for(iterator i = begin(); i != end(); ++i)
		std::cout << i->first() << "-" << i->last() << ":" << integrity::to_string(i->status()) << "   ";
	std::cout << std::endl;
}

} // namespace fio
