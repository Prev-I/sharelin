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

#include <boost/bind.hpp>

#include "transfer.hpp"
#include "../search.hpp"
#include "../app.hpp"
#include "foreach.hpp"

namespace dl {

Transfer::Transfer():
	traf_(*app::GetTraffIn()),
	fetcher_(new Fetcher(validator_, sources_)),
	connector_(new Connector(*fetcher_, sources_)),
	ticker_(app::io())
	{
	}	

void Transfer::start(File f, FileMapPtr m, share::WeakInfo i, Handler h)
{
	assert(!map_);

	file_ = f;
	map_ = m;
	info_ = i;
	handler_ = h;

	srch::Criteria crt;
	crt.sha1 = info_->sha1;
	crt.ttr = info_->ttr;
	crt.md5 = info_->md5;
	crt.ed2k = info_->ed2k;

	searcher_ = SearchMan::inst().create(crt, srch::AUTO);

	validator_.start(info_->path, map_);
	validator_.set_tree(info_->tigerTree);
	fetcher_->start(file_, map_, info_);
	connector_->start();
	ticker_.tick(boost::posix_time::seconds(1), boost::bind(&Transfer::tick, this));
}

void Transfer::stop_work()
{
	SearchMan::inst().detach(searcher_);
	validator_.stop();
	fetcher_->stop();
	connector_->stop();
	ticker_.cancel();
}

void Transfer::stop()
{
	stop_work();

	Handler h;
	h.swap(handler_);
}

void Transfer::done()
{
	stop_work();

	Handler h;
	h.swap(handler_);
	h();
}


std::vector<Downloader::Ptr> Transfer::dump_downloaders() const
{
	std::vector<Downloader::Ptr> v;

	foreach(Downloader::Ptr p, fetcher_->downloaders())
		v.push_back(p);
	foreach(Downloader::Ptr p, connector_->downloaders())
		v.push_back(p);

	return v;
}

bool Transfer::has_source(Guid guid) const
{
	Sources::const_iterator i = sources_.begin();

	while(i != sources_.end() && i->second.guid != guid) ++i;

	return i != sources_.end();
}

void Transfer::accept(TcpSocketPtr sock, ip::Endpoint ep)
{
	assert(map_);

	Downloader::Ptr p(new Downloader(sock, ep, sources_));
	fetcher_->insert(p);
}

void Transfer::tick()
{
	if(is_idle())
	{
		done();
		return;
	}

	ticker_.tick(boost::posix_time::seconds(1), boost::bind(&Transfer::tick, this));
	
	assert(searcher_.attached());
	std::vector<srch::Result> results;
	searcher_.dumpResults(std::back_inserter(results));
	searcher_.clear();
	foreach(const srch::Result& r, results)
		add_source(r.host);
}

std::size_t Transfer::rate() const
{
	std::size_t r = 0;

	foreach(Downloader::Ptr p, fetcher_->downloaders())
		r += p->traf().rate();
	foreach(Downloader::Ptr p, connector_->downloaders())
		r += p->traf().rate();

	return r;
}

void Transfer::add_source(const SourceHost& source)
{
	sources_[source.endpoint] = source;
}

bool Transfer::is_idle() const
{
	return 
		!( 
			validator_.busy() || 
			fetcher_->active() || 
			connector_->active() || 
			( map_->status() != Integrity::FULL && map_->status() != Integrity::VALID ) 
		);
}


} // namespace dl

