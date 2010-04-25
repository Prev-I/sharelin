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
#include <set>
#include <stdexcept>
#include "types.hpp"
#include "sharedfileinfo.hpp"

class Application;

class ShareManager
{
public:
	enum {FILE_INVALID};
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

	ShareManager(Application& app);
	void Start();
	SFInfoPtr GetInfo(ID id);
	void Attach(ID id, Subscriber* p);
	void Detach(ID id, Subscriber* p);
	SFInfoPtr FindByPath(const std::string& path);

private:
	typedef std::map <ID, SFInfoPtr> SharedFiles;
	typedef std::set <Subscriber*> SubscribersPtrs;
	typedef std::map <ID, SubscribersPtrs> SubscribersContainer; 
	
	bool Load();
	bool Save();
	void Notify(ID id, int event);

	Application& app_;

	SharedFiles files_;
	SubscribersContainer subscribers_;
};

#endif //SHAREMANAGER_HPP

