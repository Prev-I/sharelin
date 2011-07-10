/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov <savthe@gmail.com>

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

#ifndef FILEREADBUFFER_HPP
#define FILEREADBUFFER_HPP

#include "filerange.hpp"
#include "types.hpp"
#include <vector>
#include <assert.h>
#include "sharedfile.hpp"

class FileReadBuffer
{
public:
	struct NotAssigned: public std::runtime_error 
	{
		NotAssigned(): std::runtime_error("No file assigned") {}
	};

	struct AlreadyAssigned: public std::runtime_error 
	{
		AlreadyAssigned(): std::runtime_error("The file is already assigned") {}
	};

	FileReadBuffer(unsigned int maxMem = 32 * 1024): maxMem_(maxMem), pFile_(0), offset_(0) {}
	~FileReadBuffer();

	bool Assigned() const { return pFile_; }
	FileRange GetRange() const { return range_; }
	bool Empty() const { return offset_ == buffer_.size(); }

	void Assign(const SharedFile&);
	void SetRange(const FileRange&);
	void Close();

	template <typename OutIter>
	void Read(OutIter out, uint length)
	{
		if(!Assigned()) throw NotAssigned();

		if(range_.Length() < length) throw std::range_error("Requested length is more than expected");

		while(length)
		{
			if(offset_ == buffer_.size()) UpdateBuffer();
			assert(offset_ < buffer_.size()); 
			const uint n = std::min(length, buffer_.size() - offset_);
			std::copy(buffer_.begin() + offset_, buffer_.begin() + offset_ + n, out);
			std::advance(out, n);
			range_.Offset(range_.Offset() + n);
			length -= n;
		}
	}

private:
	void UpdateBuffer();
	typedef std::vector<char> Buffer;
	uint maxMem_;
	SharedFile* pFile_;
	Buffer buffer_;
	uint offset_;
	FileRange range_;
};

#endif //FILEREADBUFFER_HPP

