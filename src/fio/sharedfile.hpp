/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2012  Andrey Stroganov <savthe@gmail.com>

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

#ifndef FIO_SHAREDFILE_HPP
#define FIO_SHAREDFILE_HPP

#include "ticket.hpp"
#include "filerange.hpp"
#include "partialfile.hpp"
#include "fileinfo.hpp"

namespace fio {

class SharedFile
{
public:
	SharedFile(const std::string&);

	Ticket make_ticket(const FileRange&, Ticket::Type);
	void read(char*, const FileRange&, const Ticket&);
	void write(char*, const FileRange&, const Ticket&);
	void commit(Ticket&);

private:
	PartialFile file_;
	FileInfo info_;
};

} // namespace fio

#endif // FIO_SHAREDFILE_HPP


