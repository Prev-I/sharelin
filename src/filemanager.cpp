/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2010  Andrey Stroganov <savthe@gmail.com>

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

#include "filemanager.hpp"
#include "debug.hpp"

void FileManager::Transfer(const std::string& from, const std::string& to)
{
	Pointers::iterator i = pointers_.find(from);	
	if(i == pointers_.end()) return;
	AsyncFilePtr p = i->second;
	fio::Flags flags = p->flags();
	p->Close();
	try { p->Open(to, flags); }
	catch( std::exception& e )
	{
		p->Open(from, flags);
		throw;
	}
}

File FileManager::Open(const std::string& path, fio::Flags flags)
{
	AsyncFilePtr p;

	Pointers::iterator i = pointers_.find(path);
	if(i != pointers_.end())
	{
		p = i->second;
		if((flags & i->second->flags()) != flags)
		{
			fio::Flags oldFlags = p->flags();
			p->Close();
			try {
				p->Open(path, flags);
			}
			catch (fio::error::SystemError&)
			{
				p->Open(path, oldFlags);
				throw;
			}
		}
	}
	else
	{
		p = AsyncFilePtr(new fio::AsyncFile);
		p->Open(path, flags);
		pointers_[path] = p;
	}

	return File(this, p);
}

void FileManager::Close(AsyncFilePtr& pFile)
{
	//PRINT2("Closing shared file with refs:", pFile.use_count());
	pFile.reset();
	for(Pointers::iterator i = pointers_.begin(); i != pointers_.end(); ++i)
	{
		if(i->second.unique())
		{
			i->second->Close();
			pointers_.erase(i);
			break;
		}
	}

	//PRINT("Close finished");
}

