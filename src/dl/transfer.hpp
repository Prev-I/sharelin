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

#ifndef DL_TRANSFER_HPP
#define DL_TRANSFER_HPP

#include "fetcher.hpp"
#include "connector.hpp"
#include "sources.hpp"
#include "../share/weakinfo.hpp"
#include "../filemap.hpp"
#include "../file.hpp"
#include "../sourcehost.hpp"
#include "guid.hpp"
#include "../traf_client.hpp"
#include "validator.hpp"
#include "../search/searcher.hpp"
#include "ticker.hpp"

namespace dl {

class Transfer
{
public:
	typedef boost::function<void()> Handler;

	Transfer();

	void start(File, FileMapPtr, share::WeakInfo, Handler);
	void stop();
	void accept(TcpSocketPtr, ip::Endpoint);
	void add_source(const SourceHost&);
	std::size_t count_downloaders() const { return fetcher_->downloaders().size() + connector_->downloaders().size(); }
	std::size_t count_sources() const { return sources_.size(); }

	const Sources& sources() const { return sources_; }
	std::vector<Downloader::Ptr> dump_downloaders() const;
	bool has_source(Guid) const;
	std::size_t rate() const;

private:
	bool is_idle() const;
	void tick();
	void done();
	void stop_work();

	share::WeakInfo info_;
	FileMapPtr map_;
	File file_;

	srch::Searcher searcher_;
	TrafClient traf_;
	Sources sources_;
	Validator validator_;
	Fetcher::Ptr fetcher_;
	boost::shared_ptr<Connector> connector_;
	Ticker ticker_;
	Handler handler_;
};

} // namespace dl

#endif // DL_TRANSFER_HPP

