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

#include "filereadbuffer.hpp"
#include "sharedfile.hpp"

void FileReadBuffer::Assign(const SharedFile& f)
{
	if(pFile_) throw AlreadyAssigned();
	pFile_ = new SharedFile(f);
}

void FileReadBuffer::SetRange(const FileRange& r)
{
	offset_ = 0;
	range_ = r;
	buffer_.clear();
}

void FileReadBuffer::Close()
{
	if(pFile_) pFile_->Close();
	offset_ = 0;
	range_.Reset();
	buffer_.clear();
}

void FileReadBuffer::UpdateBuffer()
{
	assert(offset_ == buffer_.size());
	assert(pFile_);
	offset_ = 0;
	const uint len = std::min(range_.Length(), file_offset_t(maxMem_));
	buffer_.resize(len);
	pFile_->Read(&buffer_[0], range_.Length(), range_.Offset());
}

FileReadBuffer::~FileReadBuffer()
{
	Close();
}

