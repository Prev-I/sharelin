/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011 Andrey Stroganov <savthe@gmail.com>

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

#include <stdexcept>

#include <boost/bind.hpp>

#include "share_sync.hpp"
#include "app.hpp"
#include "settings.hpp"
#include "foreach.hpp"
#include "filesystem.hpp"
#include "share.hpp"
#include "verb.hpp"

using boost::bind;

ShareSync::ShareSync():
	ticker_(app::io()),
	active_(false)
{
}

void ShareSync::start()
{
	verb2::shr << "Starting share syncer" << std::endl;

	if(active_) throw std::runtime_error("already started");

	active_ = true;

	start_work();
}

void ShareSync::start_work()
{
	verb2::shr << "Syncing shared files" << std::endl;

	scan_.clear();
	found_.clear();

	scan_.assign(app::settings()->share.folders.begin(), app::settings()->share.folders.end());

	thread_ = boost::thread(bind(&ShareSync::work, this));
}

void ShareSync::work()
{
	foreach(const std::string& f, scan_)
	{
		try 
		{ 
			FileSystem::ScanDirectory(f, std::inserter(found_, found_.begin()), FileSystem::predicate::FileSizeAtLeast(1), FileSystem::FOLLOW); 
		}
		catch(std::exception& e) { }

		if (!active_) return;
	}

	app::io().post(bind(&ShareSync::done, this));
}

void ShareSync::done()
{
	if(!active_) return;

	verb1::shr << "Found items: " << found_.size() << std::endl;

	std::vector<share::WeakInfo> v;
	share::inst().dump(v);

	std::set<std::string> storing;

	foreach(share::WeakInfo i, v) 
		if (!i->partial)
			storing.insert(i->path);

	std::set <std::string> intersect;
	std::set <std::string> created;
	std::set <std::string> removed;

	std::set_intersection(found_.begin(), found_.end(), storing.begin(), storing.end(), std::inserter(intersect, intersect.begin()));
	std::set_symmetric_difference(intersect.begin(), intersect.end(), storing.begin(), storing.end(), std::inserter(removed, removed.begin()));
	std::set_symmetric_difference(intersect.begin(), intersect.end(), found_.begin(), found_.end(), std::inserter(created, created.begin()));

	foreach (const std::string& s, removed) 
	{
		verb1::shr << "Removing file: " << s << std::endl;
		share::inst().remove(s);
	}

	foreach (const std::string& s, created) 
	{
		verb1::shr << "Adding file: " << s << std::endl;
		share::inst().add(s);
	}

	verb1::shr << "Shared files synced" << std::endl;

	ticker_.tick(boost::posix_time::minutes(60), bind(&ShareSync::start_work, this));
}

void ShareSync::stop()
{
	active_ = false;
	thread_.join();
	ticker_.cancel();
}

