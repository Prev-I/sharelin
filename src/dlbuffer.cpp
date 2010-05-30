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

#include "dlbuffer.hpp"

DLBuffer::DLBuffer(SharedFile f, FileMapPtr p, file_offset_t max):
	file_(f), pMap_(p), maxLength_(max), offset_(0)
{
}

void DLBuffer::Write(const char* buf, file_offset_t length)
{
	Action();

	if(offset_ + length > range_.Last()) 
		throw std::range_error ("Length bigger than expected");

	file_.Write(buf, length, offset_);
	offset_ += length;

	if(offset_ == range_.Last() + 1)
	{
		pMap_->SetFull(range_);
		Disable();
	}
}

void DLBuffer::Disable()
{
	range_.Reset();
	pMap_.reset();
	file_.Close();
}

void DLBuffer::Force(FileRange r)
{
	Action();

	if(!range_.Empty()) pMap_->SetEmpty(range_);

	if(pMap_->IsRangeEmpty(r))
	{
		range_ = r;
		offset_ = r.Offset();
		pMap_->SetActive(range_);
	}
	else throw std::range_error("Don't need this range");
}

DLBuffer::~DLBuffer()
{
	if(!IsDisabled()) pMap_->SetEmpty(range_);
}

