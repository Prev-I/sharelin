/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C)  2008-2010 Andrey Stroganov <savthe@gmail.com>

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

#ifndef TRAFMANAGER_HPP
#define TRAFMANAGER_HPP

#include "time.hpp"
#include <algorithm>

class TrafManager
{
public:
	TrafManager(uint in = 0, uint out = 0): 
		maxin_(in), maxout_(out), curin_(0), curout_(0), last_(0) {}
	void MaxIn(uint in) { maxin_ = in; }
	void MaxOut(uint out) { maxout_ = out; }
	void OnTimer()
	{
		if(Time::Now() != last_)
		{
			last_ = Time::Now();
			curin_ = maxin_;
			curout_ = maxout_;
		}
	}

	uint UseIn(uint n)
	{
		uint use = std::min(n, maxin_ - curin_);
		curin_ += use;
		return use;
	}

	uint UseOut(uint n)
	{
		uint use = std::min(n, maxout_ - curout_);
		curout_ += use;
		return use;
	}

	uint LeftIn() const { return maxin_ - curin_; }
	uint LeftOut() const { return maxout_ - curout_; }

private:
	uint maxin_;
	uint maxout_;
	uint curin_;
	uint curout_;
	std::time_t last_;
};

#endif //TRAFMANAGER_HPP

