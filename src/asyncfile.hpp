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

#ifndef ASYNCFILE_HPP
#define ASYNCFILE_HPP

#include "types.hpp"
#include <boost/iostreams/device/file.hpp>
#include <boost/iostreams/positioning.hpp>
#include <stdexcept>
#include <string>

class AsyncFile
{
public:
	enum ErrorCode {OPEN_MODE};
	class Error: public std::exception
	{
	public:
		Error(ErrorCode err): code_(err) {}
		ErrorCode Code() const { return code_; }
	private:
		ErrorCode code_;
	};

	enum Mode {READONLY = 1, RW};

	void Open(const std::string& fileName, Mode mode);
	void Close();
	void Read(int64 offset, char* buffer, int64 length);
	void Write(int64 offset, const char* buffer, int64 length);
	bool Opened() const;

private:
	boost::iostreams::file file_;
	std::string name_;
	Mode mode_;
};

#endif //ASYNCFILE_HPP

