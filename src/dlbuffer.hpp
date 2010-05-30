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
#include <boost/utility.hpp>
#include "sharedfile.hpp"
#include "filemap.hpp"
#include "filerange.hpp"
#include "stdexcept"
#include "filemapptr.hpp"

class DLBuffer: public boost::noncopyable
{
public:
	typedef boost::shared_ptr<DLBuffer> Ptr;
	DLBuffer(SharedFile f, FileMapPtr p, file_offset_t max = 100 * 1024);
	void SetMax(file_offset_t max) { maxLength_ = max; }
	void Write(const char* buf, file_offset_t length);
	void Force(FileRange);
	file_offset_t CurrentOffset() { return offset_; }
	FileRange GetRange() const { return range_; }
	void Reset() { range_.Reset(); } 
	~DLBuffer();

	template <typename T>
	void Init(T begin, T end)
	{
		Action();

		if(!range_.Empty()) pMap_->SetEmpty(range_);

		range_.Reset();
		range_ = pMap_->GetEmptyRange(begin, end, maxLength_);
		pMap_->SetActive(range_);
		offset_ = range_.Offset();
		if(range_.Empty()) throw std::range_error("Don't have ranges");
	};

	void Action() const { if(IsDisabled()) throw std::runtime_error("Buffer is disabled"); }

	bool IsDisabled() const { return !pMap_; }
	
private:
	void Disable();
	SharedFile file_;
	FileMapPtr pMap_;
	file_offset_t maxLength_;
	file_offset_t offset_;
	FileRange range_;
};

#endif //DLBUFFER_HPP

