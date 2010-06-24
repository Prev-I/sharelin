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

#include "filesystem.hpp"
#include <boost/filesystem.hpp>
#include <boost/lexical_cast.hpp>

namespace bfs = boost::filesystem;
using boost::lexical_cast;

namespace FileSystem {

std::string MakeAvailableName(const std::string& base)
{
	std::string name = base;
	for(int i = 1; i < 10000 && Exists(name); ++i)
		name = base + "_" + lexical_cast<std::string>(i);
	return name;
}

bool Exists(const std::string& path)
{
	bfs::path p(path);
	return bfs::exists(p);
}

void PrepareFolder(const std::string& path)
{
	if(!Exists(path))
		CreateDirectory(path);
}

void Rename(const std::string& path1, const std::string& path2)
{
	bfs::path p1(path1);
	bfs::path p2(path2);
	bfs::rename(p1, p2);
}

void Unlink(const std::string& path)
{
	bfs::path p(path);
	bfs::remove_all(p);
}

void CopyFile(const std::string& from, const std::string& to)
{
	bfs::path pfrom(from);
	bfs::path pto(to);
	bfs::copy_file(pfrom, pto);
}

boost::intmax_t FileSize(const std::string& path)
{
	bfs::path p(path);
	return bfs::file_size(p);
}

bool IsRegularFile(const std::string& path)
{
	bfs::path p(path);
	return bfs::is_regular(p);
}

std::string Extension(const std::string& path)
{
	bfs::path p(path);
	return p.extension();
}

std::string FileName(const std::string& path)
{
	bfs::path p(path);
	return p.filename();
}

void CreateDirectory(const std::string& path)
{
	bfs::path p(path);
	bfs::create_directory(p);
}

} //namespace file_system
