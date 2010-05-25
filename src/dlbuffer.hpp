/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009-2010 Andrey Stroganov <savthe@gmail.com>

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

#ifndef DLBUFFER_HPP
#define DLBUFFER_HPP

#include <types.hpp>
#include <boost/shared_ptr.hpp>
#include "sharedfile.hpp"
#include <boost/utility.hpp>
#include "filemap.hpp"

class DLBuffer: boost::noncopyable
{
public:
	PFILEMAP!!!!!!!!!!!!!!!!!
	DLBuffer(SharedFile f, FileMapPtr p, file_offset_t max = 100 * 1024);
	void SetMax(file_offset_t max) { maxLength_ = max; }
	void Write(const char* buf, file_offset_t length);
	bool Force(Range);
	file_offset_t CurrentOffset() { return offset_; }
	Range GetRange() const { return range_; }
	~DLBuffer();

	template <typename T>
	bool Init(T begin, T end)
	{
		if(!range_.Empty()) SetEmpty(range_.Offset(), range_.Length());
		range_.Clear();
		FileRangeList tmp;
		std::copy(begin, end, std::back_inserter(tmp));
		file_offset_t off;
		file_offset_t len;
		if(pMap_->GetEmptyPart(off, len, tmp))
			range_.Set(off, len);
		offset_ = off;
		return !range_.Empty();
	};
	
private:
	typedef boost::shared_ptr<FileMap> FileMapPtr;
	file_offset_t maxLength_;
	Range range_;
	FileMapPtr pMap_;
	SharedFile file_;
};

#endif //DLBUFFER_HPP

