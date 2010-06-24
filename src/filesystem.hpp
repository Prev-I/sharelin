/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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
#include <boost/filesystem.hpp>
#include <assert.h>

namespace FileSystem
{
	bool Exists(const std::string& path);
	boost::intmax_t FileSize(const std::string& path);
	std::string Extension(const std::string& path);
	std::string FileName(const std::string& path);
	void Rename(const std::string& path1, const std::string& path2);
	void CreateDirectory(const std::string& path);
	bool IsRegularFile(const std::string& path);
	void Unlink(const std::string& path);
	void CopyFile(const std::string& from, const std::string& to);
	void PrepareFolder(const std::string&);
	std::string MakeAvailableName(const std::string& base);

	template <typename OutIter>
	void ScanDirectory(const std::string& strPath, OutIter out, bool walkDirs = false)
	{

		typedef boost::filesystem::directory_iterator iterator;

		if(!Exists(strPath)) return;

		boost::filesystem::path p(strPath);
//		if(boost::filesystem::is_symlink(p)) return;
		iterator end;
		iterator i;

		try { i = iterator(p); }
		catch(std::exception&) { return; }	
		
		for(; i != end; ++i)
		{
			if(boost::filesystem::is_symlink(i->path())) continue;

			if(boost::filesystem::is_directory(i->status()) || boost::filesystem::is_regular_file(i->status()))
				*out++ = i->string();
			if(walkDirs && boost::filesystem::is_directory(i->status()))
				ScanDirectory(i->string(), out, walkDirs);
		}
	}
}

#endif //FILESYSTEM_HPP

