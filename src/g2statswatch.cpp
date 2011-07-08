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

#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/bind.hpp>

#include "g2statswatch.hpp"
#include "system.hpp"

using boost::lexical_cast;
using boost::iequals;
using boost::posix_time::seconds;
using boost::trim;
using boost::bind;

G2StatsWatch::G2StatsWatch(ba::io_service& io):
	pAnt_(new HttpAnt(io, 16 * 1024)),
	periodFetch_(Time::Minutes(10))
{
}

void G2StatsWatch::OnFinished(const HttpAnt::Error& err)
{
	if(err)
	{
		System::LogBas() << "Couldn't fetch G2 statistics ==> " << err.Message() << std::endl;
		return;
	}

	System::LogBas() << "Successfuly fetched G2 statistics" << std::endl;
	std::stringstream s;
	std::ostream_iterator<char> i(s);
	pAnt_->CopyContent(i);
	std::string name;
	while(s >> name)
	{
		try
		{
			std::string value;
			std::getline(s, value);
			trim(value);
			if(iequals(name, "time")) stats_.timestamp = lexical_cast<std::time_t>(value);
			else if(iequals(name, "leaves")) stats_.leaves = lexical_cast<unsigned int>(value);
			else if(iequals(name, "hubs")) stats_.hubs = lexical_cast<unsigned int>(value);
			else if(iequals(name, "uniques")) stats_.uniques = lexical_cast<unsigned int>(value);
		}
		catch (std::exception& e)
		{
			System::LogBas() << "Error during parsing of G2 statistics ==> " << e.what() << std::endl;
		}
	}
}

void G2StatsWatch::OnTimer()
{
	if(periodFetch_.Set())
	{
		System::LogBas() << "Fetching G2 statistics" << std::endl;
		pAnt_->Run("http://crawler.trillinux.org/export/network.txt", bind(&G2StatsWatch::OnFinished, this, _1));
	}
}

void G2StatsWatch::Shutdown()
{
	if(!pAnt_->Closed()) pAnt_->Cancel();
}
