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

#ifndef HUBCACHE_HPP
#define HUBCACHE_HPP
#include <boost/multi_index_container.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include <boost/multi_index/member.hpp>
#include "types.hpp"
#include "ip.hpp"
#include "period.hpp"
#include <stdexcept>
#include "g2nodeinfo.hpp"

class HubCache 
{
	struct key_endpoint{};
	struct key_timestamp{};

	typedef boost::multi_index_container<
		G2::HubInfo, boost::multi_index::indexed_by<
			boost::multi_index::ordered_unique<
				boost::multi_index::tag<key_endpoint>, BOOST_MULTI_INDEX_MEMBER(G2::HubInfo, ip::Endpoint, endpoint)>,
			boost::multi_index::ordered_non_unique<
				boost::multi_index::tag<key_timestamp>, BOOST_MULTI_INDEX_MEMBER(G2::HubInfo, uint32, timestamp), std::greater<uint32> > >
	> HubSet;

public:
	class NotFound: public std::runtime_error
	{
	public:
		NotFound(): std::runtime_error("Hub not found") {}
	};

	HubCache();
	void Add(ip::Endpoint ep, uint32 ts) ;
	void Add(const G2::HubInfo& info);
	void Remove(ip::Endpoint ep);
	void Remove(ip::Address ip);
	ip::Endpoint RandomEndpoint() const;
	G2::HubInfo Find(ip::Address ip) const;
	bool Save();
	bool Start(const std::string& fname);
	std::size_t Size() const;
	void OnTimer();

	template <typename Iterator, typename Functor> 
	void Dump(Iterator iter, Functor f, size_t maxSize = 0)
	{
		size_t size = maxSize == 0 ? cache_.size() : maxSize;
		HubSet::index_iterator<key_timestamp>::type i;
		for(i = cache_.get<key_timestamp>().begin(); size > 0 && i != cache_.get<key_timestamp>().end(); --size, ++i)
			*iter = f(*i);
	}

private:
	HubSet cache_;
	std::string hubsFile_;
	Time::Period periodSave_;
};
	
#endif //HUBCACHE_HPP
