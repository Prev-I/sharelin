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

#ifndef SHAREMANAGER_HPP
#define SHAREMANAGER_HPP

#include <map>
#include <set>
#include <stdexcept>
#include "types.hpp"
#include "sharedfileinfo.hpp"
#include <list>

class Application;

class ShareManager
{
public:
	enum {FILE_INVALID, FILE_REMOVED};
	class Subscriber
	{
	public:
		virtual void OnEvent(int event) = 0;
	};

	class NotFound: public std::runtime_error
	{
	public:
		NotFound(): std::runtime_error("Object not found") {}
	};

	class AlreadyExist: public std::runtime_error
	{
	public:
		AlreadyExist(): std::runtime_error("Object is already shared") {}
	};

	ShareManager(Application& app);
	void Start();
	//SFInfoPtr GetInfo(ID id);
	void Attach(SFInfoPtr pInfo, Subscriber* pSubscriber);
	void Detach(SFInfoPtr pInfo, Subscriber* pSubscriber);
	SFInfoPtr FindByPath(const std::string& path);
	SFInfoPtr Add(const SharedFileInfo& info);
	void Remove(SFInfoPtr p);
	void Shutdown();

private:
	typedef std::set <SFInfoPtr> PtrsContainer;
	typedef std::set <Subscriber*> SubscribersPtrs;
	typedef std::map <SFInfoPtr, SubscribersPtrs> SubscribersContainer; 
	
	bool Load();
	bool Save();
	void Notify(SFInfoPtr p, int event);

	Application& app_;

	PtrsContainer ptrs_;
	SubscribersContainer subscribers_;
};

#endif //SHAREMANAGER_HPP

