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

#include "syncer.hpp"
#include "../settings.hpp"
#include "foreach.hpp"
#include "../filesystem.hpp"
#include "../share.hpp"
#include "../verb.hpp"
#include "util.hpp"
#include "../io.hpp"
#include "../app.hpp"

using boost::bind;
using util::now;
using util::since;

namespace share_details {

Syncer::Syncer(Storage& s): storage_(s)
{
}

void Syncer::sync(CompletionHandler h)
{
	if(handler_) throw std::logic_error("Syncer is already active");

	verb2::shr << "Syncing shared files" << std::endl;
	handler_ = h;
	cancel_ = false;

	std::vector<std::string> v(app::settings()->share.folders.begin(), app::settings()->share.folders.end());
	v.push_back(app::settings()->general.complete);
	scan_.assign(v.begin(), v.end());

	thread_ = boost::thread(bind(&Syncer::work, this));
}

void Syncer::work()
{
	foreach(const std::string& f, scan_)
	{
		try 
		{ 
			FileSystem::ScanDirectory(f, std::inserter(found_, found_.begin()), FileSystem::predicate::FileSizeAtLeast(1), FileSystem::FOLLOW); 
		}
		catch(std::exception& e) { }

		if (cancel_) return;
	}

	app::io().post(bind(&Syncer::done, this));
}

void Syncer::process_results()
{
	verb1::shr << "Found items: " << found_.size() << std::endl;

	std::vector<SharedFile> v;
	app::share().dump(v);

	std::set<std::string> storing;

	foreach(SharedFile f, v) 
	{
		if (!f.partial())
			storing.insert(f.path());
	}

	std::set <std::string> intersect;
	std::set <std::string> created;
	std::set <std::string> removed;

	std::set_intersection(found_.begin(), found_.end(), storing.begin(), storing.end(), std::inserter(intersect, intersect.begin()));
	std::set_symmetric_difference(intersect.begin(), intersect.end(), storing.begin(), storing.end(), std::inserter(removed, removed.begin()));
	std::set_symmetric_difference(intersect.begin(), intersect.end(), found_.begin(), found_.end(), std::inserter(created, created.begin()));

	foreach (const std::string& s, removed) 
	{
		verb1::shr << "Removing file: " << s << std::endl;
		app::share().remove(s);
	}

	foreach (const std::string& s, created) 
	{
		verb1::shr << "Adding file: " << s << std::endl;
		app::share().add(s);
	}

	verb1::shr << "Shared files synced" << std::endl;
}

void Syncer::done()
{
	if(!cancel_) process_results();

	scan_.clear();
	found_.clear();

	CompletionHandler h;
	h.swap(handler_);
	h();
}

void Syncer::cancel()
{
	cancel_ = true;
	thread_.join();
}

} // namespace share_details
