/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#ifndef G2STATSWATCH_HPP
#define G2STATSWATCH_HPP

#include "io.hpp"
#include "g2stats.hpp"
#include "httpant.hpp"
#include "period.hpp"

class G2StatsWatch
{
public:
	G2StatsWatch(ba::io_service&);
	void OnTimer();
	void Shutdown();
	G2::Statistics GetStats() const { return stats_; }
	static const char* Provider() { return "http://crawler.trillinux.org"; }

private:
	boost::shared_ptr<HttpAnt> pAnt_;
	void OnFinished(const HttpAnt::Error&);
	Time::Period periodFetch_;
	G2::Statistics stats_;
};

#endif //G2STATSWATCH_HPP
