/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2010  Andrey Stroganov <wieldar@gmail.com>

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

#include "asyncfile.hpp"

void AsyncFile::Open(const std::string& fileName, AsyncFile::Mode mode)
{
	std::ios_base::openmode m = std::ios_base::binary;
	switch (mode)
	{
		case READONLY: m |= BOOST_IOS::in; break;
		case RW: m |= BOOST_IOS::in | BOOST_IOS::out; break;
		default:
			 throw Error(OPEN_MODE);
	}

	file_.open(fileName.c_str(), m);
	mode_ = mode;
}

void AsyncFile::Read(int64 offset, char* buffer, int64 length)
{
	boost::iostreams::seek(file_, offset, BOOST_IOS::cur);
	file_.read(buffer, length);
}

void AsyncFile::Write(int64 offset, const char* buffer, int64 length)
{
	boost::iostreams::seek(file_, offset, BOOST_IOS::cur);
	file_.write(buffer, length);
}

void AsyncFile::Close()
{
	file_.close();
}

bool AsyncFile::Opened() const
{
	return file_.is_open();
}

