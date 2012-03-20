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

#ifndef PARTIALFILE_HPP
#define PARTIALFILE_HPP

#include <string>
#include <set>
#include <stdexcept>

#include "../filemap.hpp"
#include "asyncfile.hpp"

namespace fio {

class FileBuffer;

class PartialFile
{
public:
	enum Mode {READ_ONLY, READ_WRITE};

	void assign(const std::string&, Mode);
	void read(char*, std::size_t, file_offset_t);
	void write(const char*, std::size_t, file_offset_t);
	void set_integrity(FileRange, Integrity::Type);
	void release(FileBuffer*);
	

private:
	typedef std::set<FileBuffer*> Buffers;

	AsyncFile file_;
	FileMap map_;
	Mode mode_;
	std::string& name_;
	Buffers buffers_;
};

} // namespace fio

#endif // PARTIALFILE_HPP

