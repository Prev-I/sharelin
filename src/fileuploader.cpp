/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#include "fileuploader.hpp"
#include "mappedfile/mfsource.hpp"
#include <iostream>

void FileUploader::Transfer()
{
	const LargeInt MAX = 16 * 1024;
	const LargeInt bufSize = std::min(MAX, size_);

	buffer_.clear();
	buffer_.reserve(bufSize);

	try
	{
		pFile_->Read(std::back_inserter(buffer_), offset_, bufSize);
	}
	catch(MappedFile::Error& e)
	{
		std::cout << "HANDLER1 BEGIN" << std::endl;
		std::cout << e.what() << std::endl;
		handler_(bs::error_code(bs::errc::io_error, bs::system_category));
		std::cout << "HANDLER1 END" << std::endl;
		return;
	}

	offset_ += bufSize;
	size_ -= bufSize;	

	ba::async_write(socket_, ba::buffer(buffer_), boost::bind(&FileUploader::OnSent, this, ba::placeholders::error));
}

void FileUploader::Init(FileUploader::FilePtr pFile, boost::intmax_t offset, boost::intmax_t size)
{
	pFile_ = pFile;
	offset_ = offset;
	size_ = size;
}

void FileUploader::OnSent(const bs::error_code& err)
{
	if(!err)
	{
		if(size_ > 0)
			Transfer();
		else
		{
			std::cout << "HANDLER2 BEGIN" << std::endl;
			handler_(bs::error_code());
			std::cout << "HANDLER2 END" << std::endl;
		}

	}
	else
	{
		std::cout << "HANDLER3 BEGIN" << std::endl;
		handler_(err);
		std::cout << "HANDLER3 END" << std::endl;
	}
}
