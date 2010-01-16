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

#ifndef ASYNCFILE_HPP
#define ASYNCFILE_HPP

#include <boost/iostreams/device/mapped_file.hpp>
#include <boost/shared_ptr.hpp>
#include <string>
#include <stdexcept>

class AsyncFile
{
public:
	class Error: public std::runtime_error
	{
		public:
			Error(const std::string& err): std::runtime_error(err) {}
	};

	typedef boost::shared_ptr<AsyncFile> Ptr;
	enum {MAX_SIZE = 20 * 1024 * 1024};
	AsyncFile() {};
	AsyncFile(const std::string& path);
	
	void Open(const std::string& path);
	bool Opened() const { return file_.is_open(); }

	template <typename T>
	void Read(T i, boost::intmax_t offset, std::size_t size)
	{
		Page(offset, size);
		assert(offset_ <= offset);

		const std::size_t relativeOffset = offset - offset_;
		if(relativeOffset + size < file_.size())
			throw Error("bad file size");

		std::copy(file_.data() + relativeOffset, file_.data() + relativeOffset + size, i);
	}	
	
private:
	void Page(boost::intmax_t offset, std::size_t size)
	{
		if(!Opened())
			throw Error("file not opened");

		if(offset < offset_ || offset + size > offset_ + file_.size())
		{
			file_.close();
			const std::size_t remainder = offset % boost::iostreams::mapped_file_source::alignment();
			offset_ = offset - remainder;
			file_.open(path_, MAX_SIZE + remainder, offset_);
		}
	}

	std::string path_;
	mutable boost::iostreams::mapped_file_source file_;
	mutable boost::intmax_t offset_;
};

#endif //ASYNCFILE_HPP

