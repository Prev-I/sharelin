/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov <savthe@gmail.com>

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

#ifndef SHARE_MANAGER_HPP
#define SHARE_MANAGER_HPP

#include "types.hpp"
#include "period.hpp"
#include "../asynctask.hpp"
#include "../sharesync.hpp"
#include "../asynchash.hpp"
#include "syncer.hpp"

namespace share {

class Storage;
class LocalQht;

class Manager
{
public:
	enum Task {NOTASK, SYNC, HASH, RESCAN};

	Manager(Storage*, LocalQht*);
	~Manager();

	void start();
	void shutdown();
	void tick();
	void RequestSync() { nextTask_ = SYNC; }

private:
	bool load();
	bool save();
	void Sync();
	void OnPathsSynced(const ShareSync::Result& result);
	void HashSomething();
	void OnHashed(const async_hash::Result&);

	Storage* pStorage_;
	LocalQht* pQht_;

	util::Period periodSync_;
	async_task::Work work_;
	util::Period periodSave_;
	Task nextTask_;
	Syncer syncer_;
};

} //namespace share

#endif //SHARE_MANAGER_HPP

