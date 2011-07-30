/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#ifndef FILEINFO_HPP
#define FILEINFO_HPP

#include <string>
#include <boost/shared_ptr.hpp>

#include "hashes.hpp"
#include "types.hpp"
#include "tigertree.hpp"

struct FileInfo
{
	FileInfo(): size(0), hashed(0), hits(0), requests(0), id(0), partial(INVALID_ID) {}
	FileInfo(const std::string& p): path(p), size(0), hashed(0), hits(0), requests(0), id(0), partial(INVALID_ID) {}

	std::string title() const
	{
		if(!name.empty()) return name;
		const std::size_t i = path.find_last_of('/');
		if(i == std::string::npos) return path;
		return path.substr(i + 1);
	}
	
	std::string name;
	std::string path;
	Hashes::SHA1 sha1;
	Hashes::MD5 md5;
	Hashes::ED2K ed2k;
	Hashes::TTR ttr;
	Hashes::BP bp;
	file_offset_t size;
	time_t hashed;
	uint hits;
	uint requests;
	ID id;
	ID partial;
	TigerTree tigerTree; 
};

typedef boost::shared_ptr<FileInfo> FileInfoPtr;

#endif //FILEINFO_HPP

