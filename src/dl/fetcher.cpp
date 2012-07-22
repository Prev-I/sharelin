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

#include "fetcher.hpp"
#include "../traf.hpp"
#include "../io.hpp"
#include "../trafmanager.hpp"
#include "../filemap.hpp"
#include "../verb.hpp"
#include "http_task.hpp"
#include "util.hpp"
#include "foreach.hpp"
#include "../share.hpp"

using util::since;
using util::now;
using boost::bind;

namespace dl {

Fetcher::Fetcher(Validator& v, Sources& s):
	range_destribute_(downloaders_),
	traf_(app::traf_in()),
	active_(false),
	validator_(v),
	sources_(s),
	ticker_(app::io())
	{
	}

void Fetcher::start(File f, FileMapPtr m, share::WeakInfo i)
{
	file_ = f;
	map_ = m;
	info_ = i;
	active_ = true;

	range_destribute_.set_map(map_);
	ticker_.tick(boost::posix_time::seconds(1), bind(&Fetcher::tick, this));
}

bool Fetcher::need_sources()
{
	return range_destribute_.need_sources();
}

void Fetcher::tick()
{
	Downloaders ptrs(downloaders_);

	foreach(Downloader::Ptr p, ptrs) 
	{
		const std::time_t timestamp = p->traf().last_activity();

		switch(p->state())
		{
			case dlr_state::QUEUED:
			{
				if(since(timestamp) > std::time_t(p->queue().pollMin) + 3)
					assign_task(p);
				break;
			}
			case dlr_state::TRANSFER:
			case dlr_state::CHAT:
			{
				if(since(timestamp) > 5)
				{
					verb2::dl << "Downloader " << p->endpoint() << " stalled " << std::endl;
					p->close();
					downloaders_.erase(p);
				}
				break;
			}
			case dlr_state::IDLE:
			case dlr_state::CLOSED:
			case dlr_state::CONNECT: assert(!"can't be here");
			{}
		}
	}

	ticker_.tick(boost::posix_time::seconds(1), bind(&Fetcher::tick, this));
}

void Fetcher::on_file(const bs::error_code& err, FileBufferPtr buf, Downloader::Ptr p)
{
	verb2::dl << "Downloader " << p->endpoint() << " has finished file fetching task: " << err.message() << std::endl;

	if(!err && active_)
	{
		file_.Sync();
		map_->set_full(buf->range());
		assign_task(p);
	}
	else
		handle_error(err, p);
}

void Fetcher::handle_error(const bs::error_code& err, Downloader::Ptr p)
{
	if(err != ba::error::operation_aborted)
		p->close();

	downloaders_.erase(p);
}

void Fetcher::on_tiger(const bs::error_code& err, BytesBufferPtr buf, Downloader::Ptr p)
{
	verb2::dl << "Downloader " << p->endpoint() << " on_tiger: " << err.message() << std::endl;

	if(err || !active_)
	{
		handle_error(err, p);
		return;
	}

	try
	{
		TigerTree t;
		t.fromBytes(buf->bytes(), buf->size(), info_->size);
		share::FileInfo f = *info_;
		f.tigerTree = t;
		app::share().update(f);
		validator_.set_tree(t);

		verb2::dl << "Got valid tiger tree. Minimal range: " << t.minimalRange() << std::endl;
		//pFileMap_->SetVerificationSize(t.minimalRange());
	}
	catch (std::exception& err)
	{
		verb2::dl << "Failed to import tiger tree: " << err.what() << std::endl;
	}

	assign_task(p);
}

void Fetcher::stop()
{
	foreach(Downloader::Ptr p, downloaders_) 
		p->close();

	ticker_.cancel();
	downloaders_.clear();
	file_.Close();
	map_.reset();
	//info_.reset();
	active_ = false;
}

void Fetcher::insert(Downloader::Ptr p)
{
	assert(active_);
	downloaders_.insert(p);
	assign_task(p);
}

void Fetcher::assign_task(Downloader::Ptr p)
{
	verb2::dl << "Assigning task to: " << p->endpoint() << std::endl;

	bool assigned = false;

	if(!p->tiger_uri().empty() && info_->tigerTree.empty())
	{
		verb2::dl << "Assigning tiger fetch: " << p->endpoint() << std::endl;

		HttpTask t(HttpTask::FETCH_TIGER, p->tiger_uri());
		t.accept_type = "application/tigertree-breadthfirst";

		BytesBufferPtr buf(new BytesReceiveBuffer);
		p->fetch(t, *buf, bind(&Fetcher::on_tiger, shared_from_this(), _1, buf, p));

		assigned = true;
	}
	else
	{
		verb2::dl << "Assigning file fetch: " << p->endpoint() << std::endl;

		Sources::iterator i = sources_.find(p->endpoint());
		std::string uri;
		if(i != sources_.end()) uri = i->second.uri;
		else uri = "/uri-res/N2R?urn:sha1:" + info_->sha1.toString();

		HttpTask t(HttpTask::FETCH_FILE, uri);
		ByteRange r = range_destribute_.select_range(p);
		if(!r.empty()) 
		{
			t.range = r;
			FileBufferPtr buf(new FileReceiveBuffer(file_));
			p->fetch(t, *buf, bind(&Fetcher::on_file, shared_from_this(), _1, buf, p));

			assigned = true;
		}
	}

	if(!assigned) 
	{
		verb2::dl << "No work for: " << p->endpoint() << std::endl;
		p->close();
		downloaders_.erase(p);
	}
}

} // namespace dl
