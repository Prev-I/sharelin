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

#ifndef FILEUPLOADER_HPP
#define FILEUPLOADER_HPP

#include <io.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/function.hpp>
#include <vector>
#include <assert.h>

namespace MappedFile
{
	class Source;
}

class FileUploader
{
	typedef boost::shared_ptr<MappedFile::Source> FilePtr;
	typedef boost::intmax_t LargeInt;
public:
	FileUploader(ba::io_service& io, ba::ip::tcp::socket& socket): io_(io), socket_(socket) {}
	void Init(FilePtr pFile, LargeInt offset, LargeInt size);
	
	template < typename SendHandler >
	void Send(SendHandler handler)
	{
		handler_ = handler;
		io_.post(boost::bind(&FileUploader::Transfer, this));
	}
private:
	typedef boost::function1<void, const bs::error_code& > HandlerFunction;
	typedef std::vector<char> Buffer;

	void Transfer();
	void OnSent(const bs::error_code& err);

	HandlerFunction handler_;
	ba::io_service& io_;
	ba::ip::tcp::socket& socket_;
	FilePtr pFile_;
	LargeInt offset_;
	LargeInt size_;
	Buffer buffer_;
};

#endif //FILEUPLOADER_HPP

