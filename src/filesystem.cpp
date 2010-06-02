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
#include "boost/filesystem.hpp"

namespace fs = boost::filesystem;
bool FileSystem::Exists(const std::string& path)
{
	fs::path p(path);
	return fs::exists(p);
}

void FileSystem::Rename(const std::string& path1, const std::string& path2)
{
	fs::path p1(path1);
	fs::path p2(path2);
	fs::rename(p1, p2);
}

void FileSystem::Unlink(const std::string& path)
{
	fs::path p(path);
	fs::remove_all(p);
}

void FileSystem::CopyFile(const std::string& from, const std::string& to)
{
	fs::path pfrom(from);
	fs::path pto(to);
	fs::copy_file(pfrom, pto);
}

boost::intmax_t FileSystem::FileSize(const std::string& path)
{
	fs::path p(path);
	return fs::file_size(p);
}

bool FileSystem::IsRegularFile(const std::string& path)
{
	fs::path p(path);
	return fs::is_regular(p);
}

std::string FileSystem::Extension(const std::string& path)
{
	fs::path p(path);
	return p.extension();
}

std::string FileSystem::FileName(const std::string& path)
{
	fs::path p(path);
	return p.filename();
}

void FileSystem::CreateDirectory(const std::string& path)
{
	fs::path p(path);
	fs::create_directory(p);
}

