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

#include "dlbuffer.cpp"

DLBuffer::DLBuffer(SharedFile f, FileMapPtr p, file_offset_t max):
	file_(f), pMap_(p), maxLength_(max)
{
}

void DLBuffer::Write(const char* buf, file_offset_t length)
{
	if(length > CurrentLength()) throw std::range_error ("Length bigger than expected");
	file_.Write(buf, length, offset_);
	offset_ += length;
}

bool DLBuffer::Force(Range r)
{
	if(!range_.Empty()) pMap_->SetEmtpy(range_);

	try { pMap_->SetActive(r); }
	catch (std::range_error&) { return false; }

	range_ = r;
	offset_ = r.Offset();
	return true;
}

DLBuffer::~DLBuffer()
{
	if(!range_.Empty()) pMap_->SetEmpty(range_);
}

