/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Sharelin Project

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

#ifndef HUBCACHE_H
#define HUBCACHE_H
#include <vector>
#include "thread.h"
#include "g2packet.h"
#include "types.h"
#include <list>
#include <boost/multi_index_container.hpp>
#include <boost/multi_index/member.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include "period.h"
#include <queue>

using boost::multi_index_container;
using namespace boost::multi_index;

class G2Node;

struct HubInfo {
	HubInfo(): timestamp(0) {};
	address4 address;
	uint32 timestamp;
};

struct hub_address{};
struct hub_timestamp{};

typedef multi_index_container<
	HubInfo, indexed_by<
		ordered_unique<
			tag<hub_address>, BOOST_MULTI_INDEX_MEMBER(HubInfo, address4, address)>,
		ordered_non_unique<
			tag<hub_timestamp>, BOOST_MULTI_INDEX_MEMBER(HubInfo, uint32, timestamp), std::greater<uint32> > >
> HubSet;

struct hubinfo_to_address4
{
	static address4 Convert(const HubInfo& info)
	{
		return info.address;
	}
};

class HubCache {
public:
	struct default_converter
	{
		HubInfo Convert(const HubInfo& info)
		{
			return info;
		}
	};
	
	template <class Converter, typename Iterator> void Dump(Iterator iter, size_t max_size = 0)
	{
		size_t size = max_size == 0 ? cache_.size() : max_size;
		HubSet::index_iterator<hub_timestamp>::type i;
		for(i = cache_.get<hub_timestamp>().begin(); size > 0 && i != cache_.get<hub_timestamp>().end(); --size, ++i)
			*iter = Converter::Convert(*i);
	}
	
	template <typename Iterator> void Dump(Iterator iter, size_t max_size = 0)
	{
		Dump<default_converter>(iter, max_size);
	}
	HubCache();
	void Add(const address4& addr, uint32 ts) ;
	void Add(const HubInfo& info);
	void Remove(const address4& addr);
	bool Save();
	bool Start();
	void Tic();

private:
	HubSet cache_;
	Mutex mx_;
	Period period_save_;
};
	
#endif //HUBCACHE_H
