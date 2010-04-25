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

#ifndef FILESYSTEM_HPP
#define FILESYSTEM_HPP

#include <string>
#include <boost/cstdint.hpp>

namespace FileSystem
{
	bool Exists(const std::string& path);
	boost::intmax_t FileSize(const std::string& path);
	std::string Extension(const std::string& path);
	std::string FileName(const std::string& path);
	void Rename(const std::string& path1, const std::string& path2);
	void CreateDirectory(const std::string& path);
}

#endif //FILESYSTEM_HPP

