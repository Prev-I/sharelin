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

#ifndef DL_FETCHER_HPP
#define DL_FETCHER_HPP

#include <boost/enable_shared_from_this.hpp>
#include <boost/noncopyable.hpp>
#include <boost/function.hpp>

#include "downloaders.hpp"
#include "sources.hpp"
#include "range_destribute.hpp"
#include "bytes_receive_buffer.hpp"
#include "file_receive_buffer.hpp"
#include "../traf_client.hpp"
#include "range_destribute.hpp"
#include "downloader.hpp"
#include "../search/searcher.hpp"
#include "io.hpp"
#include "../share/weakinfo.hpp"
#include "../filemap.hpp"
#include "filemapptr.hpp"
#include "../file.hpp"
#include "period.hpp"

namespace dl {

class Fetcher: public boost::enable_shared_from_this<Fetcher>, public boost::noncopyable
{
public:
	typedef boost::function<void()> Handler;

	Fetcher();

	void start(File, FileMapPtr, share::WeakInfo, Handler);
	void stop();
	void tick();
	void add_source(const SourceHost&);
	
private:
	bool active() const { return handler_; }

	Downloaders downloaders_;
	Sources sources_;
	RangeDestribute range_destribute_;
	TrafClient traf_;
//	srch::Searcher searcher_;
	File file_;
	FileMapPtr map_;
	Handler handler_;
	share::WeakInfo info_;
};

} // namespace dl

#endif // DL_FETCHER_HPP


