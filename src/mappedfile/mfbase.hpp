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

#ifndef MFBASE_HPP
#define MFBASE_HPP

#include <string>
#include <stdexcept>
#include <boost/iostreams/device/mapped_file.hpp>

namespace MappedFile
{

	class Error: public std::runtime_error
	{
	public:
		Error(const std::string& err): std::runtime_error(err) {}
	};

	template <class FileType> 
	class Base
	{
		enum {MAX_LENGTH = 128 * 1024 * 1024};
	public:
		Base(const std::string& path): file_(path), path_(path) {} 

		void Open(const std::string& path)
		{
			if(Opened())
				throw MappedFile::Error("AF already opened: " + path_);
			path_ = path;
			file_.open(path_);
		}

		bool Opened() const { return file_.is_open(); }

	protected:
		boost::intmax_t Offset() const { return offset_; }

		void Page(boost::intmax_t offset, std::size_t size)
		{
			if(!Opened())
				throw MappedFile::Error("file not opened");

			if(offset < offset_ || offset + size > offset_ + file_.size())
			{
				file_.close();
				const std::size_t remainder = offset % FileType::alignment();
				offset_ = offset - remainder;
				file_.open(path_, MAX_LENGTH + remainder, offset_);
				if(!Opened())
					throw MappedFile::Error("Page error");
				assert(offset_ <= offset);
				if(offset - offset_ + size > file_.size())
					throw MappedFile::Error("Paged less");

			}
		}
		FileType file_;
	private:
		std::string path_;
		boost::intmax_t offset_;
	};

}

#endif //MFBASE_HPP

