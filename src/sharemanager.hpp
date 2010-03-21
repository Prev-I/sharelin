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

#ifndef SHAREMANAGER_HPP
#define SHAREMANAGER_HPP

#include <map>
#include <stdexcept>
#include "types.hpp"

class SharedFileInfo;

class ShareManager
{
public:
	class Error: public std::runtime_error
	{
	public:
		Error(const std::string& err): std::runtime_error(err) {}
	};

	SharedFileInfo& GetInfo(ID id);

private:
	typedef std::map <ID, SharedFileInfo> SharedFiles;
	typedef std::list <ID> IDList;

	SharedFiles files_;
	IDList requestedFiles_;

};

#endif //SHAREMANAGER_HPP

