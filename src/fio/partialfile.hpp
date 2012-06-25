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

#ifndef FIO_PARTIALFILE_HPP
#define FIO_PARTIALFILE_HPP

#include <set>

#include "filemap.hpp"
#include "rcfile.hpp"
#include "ticket.hpp"

namespace fio {

class PartialFile
{
public:
	void read(char*, const FileRange&, const Ticket&);
	void write(char*, const FileRange&, const Ticket&);

	Ticket make_ticket(const FileRange&, Ticket::Type);

	void commit(Ticket&);
	void cancel(Ticket&);

	~PartialFile();
private:
	void validate_ticket(const Ticket&);
	void validate_read(const FileRange&, const Ticket&);
	void validate_write(const FileRange&, const Ticket&);

	typedef std::set<Ticket*> Tickets;

	FileMap map_;
	RcFile file_;
	Tickets tickets_;
};

} // namespace fio

#endif // FIO_PARTIAL_HPP


