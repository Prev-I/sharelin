/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov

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

#include "uicommons.h"
#include "sharemanager.h"
#include <boost/bind.hpp>
#include <functional>
#include <algorithm>
#include "misc.h"

using namespace ui;

extern ShareManager share_manager;

struct SF_to_SFStats
{
	SharedFileStats operator()(const SharedFile& sf)
	{
		SharedFileStats f;
		f.name = sf.name;
		f.size = sf.size;
		f.hits = sf.hits;
		f.requests = sf.requests;
		return f;
	}
};

ui::SFStatsContainer ui::GetOrderedSFStatistics(const std::string& sortby, const std::string& direction)
{
	SFStatsContainer v;
	share_manager.Dump(std::back_inserter(v), SF_to_SFStats());
	if(ToLower(sortby) == "size")
		std::sort(v.begin(), v.end(), boost::bind(std::less<uint64>(), boost::bind(&SharedFileStats::size, _1), boost::bind(&SharedFileStats::size, _2)));
	else if(ToLower(sortby) == "hits")
		std::sort(v.begin(), v.end(), boost::bind(std::less<uint>(), boost::bind(&SharedFileStats::hits, _1), boost::bind(&SharedFileStats::hits, _2)));
	else if(ToLower(sortby) == "requests")
		std::sort(v.begin(), v.end(), boost::bind(std::less<uint>(), boost::bind(&SharedFileStats::requests, _1), boost::bind(&SharedFileStats::requests, _2)));
	else
		std::sort(v.begin(), v.end(), boost::bind(std::less<std::string>(), boost::bind(&SharedFileStats::name, _1), boost::bind(&SharedFileStats::name, _2)));

	if(ToLower(direction) == "descending")
		std::reverse(v.begin(), v.end());

	return v;
}

std::string ui::RankedNumber(int64 x, const std::string& separator)
{
	std::string s = ToString(x);
	std::string ss;
	for(int i = s.size() - 1, j = 1; i >= 0; --i, ++j) {
		ss.insert(0, 1, s[i]);
		if(j % 3 == 0 && i > 0)
			ss = separator + ss;
	}
	return ss;	
}

std::string ui::HumanReadable(int64 x)
{
	std::string format;
	long double y = x;
	char buf[20];
	memset(buf, 0, 20);
	if(x < 1000) sprintf(buf, "%llu B", x);
	else if (x < 1024*1024) sprintf(buf, "%0.2Lf KB", y / 1024);
	else if (x < 1024*1024*1024) sprintf(buf, "%0.2Lf MB", y / (1024 * 1024));
	else sprintf(buf, "%0.2Lf GB", y / (1024 * 1024 * 1024));
	return std::string(buf);
}

int64 ui::GetSizeValue(const char* str) 
{
	int64 val;
	if(sscanf(str, "%llu", &val) != 1) return -1;
	
	if(strstr(str, "kb")) return val * 1024;
	else if(strstr(str, "mb")) return val * 1024 * 1024;
	
	return val;
}

uint ui::Progress(uint64 n, uint64 total)
{
	return total == 0 ? 0 : 100 * (n / total);
}


