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

#ifndef DL_VALIDATOR_HPP
#define DL_VALIDATOR_HPP

#include <string>

#include "tigertree.hpp"
#include "filemapptr.hpp"
#include "../asynctask.hpp"
#include "byterange.hpp"
#include "../asynchash.hpp"
#include "ticker.hpp"

namespace dl {

class Validator
{
public:
	Validator();
	void start(const std::string&, FileMapPtr);
	void set_tree(const TigerTree&);
	void stop();
	bool busy() const { return work_.Busy(); }

private:
	ByteRange select_range() const;
	void validate();
	void on_hashed(const async_hash::Result&);
	void tick();

	FileMapPtr map_;
	std::string path_;
	TigerTree tiger_;
	async_task::Work work_;
	Ticker ticker_;
};

} // namespace dl

#endif // DL_VALIDATOR_HPP

