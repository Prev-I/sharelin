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

#ifndef SHAREMANAGER_HPP
#define SHAREMANAGER_HPP

#include <map>
#include <set>
#include <stdexcept>
#include "types.hpp"
#include <list>
#include "share.hpp"

class Application;

namespace share {

class Manager
{
public:

	Manager(Application& app);
	void Start();
	//SFInfoPtr GetInfo(ID id);
	void Attach(FileInfoPtr pInfo, EventsSubscriber* pSubscriber);
	void Detach(FileInfoPtr pInfo, EventsSubscriber* pSubscriber);
	FileInfoPtr FindByPath(const std::string& path);
	FileInfoPtr Add(const FileInfo& info);
	void Remove(FileInfoPtr p);
	void Shutdown();

private:
	typedef std::set <FileInfoPtr> PtrsContainer;
	typedef std::set <EventsSubscriber*> SubscribersPtrs;
	typedef std::map <FileInfoPtr, SubscribersPtrs> SubscribersContainer; 
	
	bool Load();
	bool Save();
	void Notify(FileInfoPtr p, int event);

	Application& app_;

	PtrsContainer ptrs_;
	SubscribersContainer subscribers_;
};

} //namespace share
#endif //SHAREMANAGER_HPP

