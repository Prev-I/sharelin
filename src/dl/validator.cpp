/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2012 Andrey Stroganov <savthe@gmail.com>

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

#include "validator.hpp"
#include "../filemap.hpp"
#include "../verb.hpp"
#include "../asynctaskserver.hpp"
#include "../app.hpp"
#include "../io.hpp"

using boost::bind;

namespace dl {

Validator::Validator():  
	work_(app::GetTaskServer()),
	ticker_(app::io())
	{}

void Validator::tick()
{
	ticker_.tick(boost::posix_time::seconds(5), bind(&Validator::tick, this));
	if(!map_) return;
	if(tiger_.empty()) return;
	if(work_.Busy()) return;

	validate();
}

void Validator::on_hashed(const async_hash::Result& result)
{
	assert(!work_.Busy());

	ByteRange r = result.range;

	if(result.status == async_hash::FILE_ERROR)
	{
		verb1::dl << "ERROR during part hash " << r.first() << "-" << r.last() << std::endl;
		return;
	}

	if( result.ttr == Hashes::TTR(tiger_.get(r.offset(), r.length())) )
		map_->set_valid(r);
	else
	{
		verb2::dl << "Invalidating " << path_ << " Range: " << r.first() << "-" << r.last() << std::endl;
		map_->set_invalid(r);
	}

	validate();
}

void Validator::set_tree(const TigerTree& tiger)
{
	tiger_ = tiger;
}

void Validator::start(const std::string& path, FileMapPtr map)
{
	map_ = map;
	path_ = path;
	ticker_.tick(boost::posix_time::seconds(1), bind(&Validator::tick, this));
}

void Validator::stop()
{
	work_.Abort();
	map_.reset();
	path_.clear();
	tiger_.clear();
	ticker_.cancel();
}

void Validator::validate()
{
	ByteRange r = select_range();
	if(r.empty()) return;

	work_.Run(async_hash::Task(path_, Hashes::Mask::TTR, r, bind(&Validator::on_hashed, this, _1)));
}

ByteRange Validator::select_range() const
{
	const file_offset_t versize = tiger_.minimalRange();

	ByteRange r;

	for(FileMap::iterator i = map_->begin(); r.empty() && i != map_->end(); ++i)
	{
		if(i->color() != Integrity::FULL) continue;

		file_offset_t offset = i->first();
		if(offset % versize) offset += versize - offset % versize;
		assert(offset % versize == 0);
		if(offset > i->last()) continue;

		FileMap::iterator next = i;
		++next;
		file_offset_t length = (next == map_->end() ? i->last() - offset + 1 : versize);
		length = std::min(length, versize);

		if(offset + length - 1 <= i->last())
			r.set(offset, length);
	}

	return r;
}

} // namespace dl

