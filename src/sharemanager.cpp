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

#include "sharemanager.hpp"
#include <boost/bind.hpp>
#include <vector>
#include "settings.hpp"
#include "verbose.hpp"

extern Settings settings;
extern Verbose verb;

void ShareManager::Start()
{
}

void ShareManager::Attach(ID id, ShareManager::Subscriber* p)
{
	subscribers_[id].insert(p);
}

void ShareManager::Detach(ID id, ShareManager::Subscriber* p)
{
	SubscribersContainer::iterator i = subscribers_.find(id);
	if(i != subscribers_.end())
	{
		i->second.erase(p);
		if(i->second.empty())
			subscribers_.erase(i);
	}
}

void ShareManager::Notify(ID id, int event)
{
	SubscribersContainer::iterator i = subscribers_.find(id);
	if(i != subscribers_.end())
	{
		std::vector<Subscriber*> ptrs(i->second.begin(), i->second.end());
		std::for_each(ptrs.begin(), ptrs.end(), boost::bind(&Subscriber::OnEvent, _1, event));
	}
}

SFInfoPtr ShareManager::GetInfo(ID id)
{
	SharedFiles::iterator i = files_.find(id);

	if(i != files_.end()) return i->second;
	else throw NotFound();	
}

bool ShareManager::Load()
{
}

bool ShareManager::Save()
{
}

