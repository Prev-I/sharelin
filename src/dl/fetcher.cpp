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

#include "fetcher.hpp"
#include "../app.hpp"
#include "../trafmanager.hpp"

namespace dl {

const std::size_t DOWNLOADERS_PER_SECOND = 5;
const std::time_t SOURCE_REST_TIME = 15 * 60;

Fetcher::Fetcher():
	sources_(downloaders_),
	range_destribute_(downloaders_),
	traf_(*app::GetTraffIn())
	{
	}

void Fetcher::start(File f, FileMapPtr m, share::WeakInfo i, Handler h)
{
	file_ = f;
	map_ = m;
	info_ = i;
	handler_ = h;
	range_destribute_.set_map(map_);
}

void Fetcher::stop()
{
	file_.Close();
	map_.reset();
	//info_.reset();

	Handler h;
	h.swap(handler_);
}

void Fetcher::add_source(const SourceHost&)
{
}

void Fetcher::tick()
{
}


} // namespace dl
