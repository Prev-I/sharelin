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

#ifndef SHARE_SYNCER_HPP
#define SHARE_SYNCER_HPP

#include <set>
#include <vector>
#include <string>
#include <ctime>

#include <boost/thread.hpp>
#include <boost/function.hpp>

#include "storage.hpp"

namespace share_details {

class Syncer
{
public:
	typedef boost::function<void()> CompletionHandler;

	Syncer(Storage&);

	void cancel();
	void sync(CompletionHandler);
	bool active() const { return handler_; }

private:
	void work();
	void done();
	void process_results();

	Storage& storage_;

	boost::thread thread_;
	CompletionHandler handler_;
	bool cancel_;

	std::vector<std::string> scan_;
	std::set<std::string> found_;
};

} // namespace share_details

#endif //SHARE_SYNCER_HPP

