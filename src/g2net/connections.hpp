/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov <savthe@gmail.com>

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

#ifndef G2NET_CONNECTIONS_HPP
#define G2NET_CONNECTIONS_HPP

#include <functional>

#include <boost/iterator/transform_iterator.hpp>

#include <map>
#include <algorithm>
#include <stdexcept>

namespace g2 {

template <typename Key, typename ConnectionPtr>
class Connections
{
public:
	typedef std::map<Key, ConnectionPtr> Container;
	struct IteratorAdaptor: public std::unary_function<const std::pair<Key, ConnectionPtr>&, G2Node&>
	{
		G2Node& operator() (const std::pair<Key, ConnectionPtr>& p) const
		{
			return *p.second;
		}
	};
	
	typedef boost::transform_iterator<IteratorAdaptor, typename Container::iterator> iterator;
	typedef boost::transform_iterator<IteratorAdaptor, typename Container::const_iterator> const_iterator;

	//typedef typename Container::iterator iterator;
	//typedef typename Container::const_iterator const_iterator;

	struct AlreadyConnectedException: public std::logic_error
	{
		AlreadyConnectedException(): std::logic_error("Already connected") {}
	};

	struct NotConnectedException: public std::logic_error
	{
		NotConnectedException(): std::logic_error("Host is not connected") {}
	};

	iterator begin() { return iterator(container_.begin()); }
	iterator end() { return iterator(container_.end()); }
	const_iterator begin() const { return const_iterator(container_.begin()); }
	const_iterator end() const { return const_iterator(container_.end()); }
	/*
	iterator begin() { return container_.begin(); }
	iterator end() { return container_.end(); }
	const_iterator begin() const { return container_.begin(); }
	const_iterator end() const { return container_.end(); }
	*/

	virtual void attach(const Key& k, ConnectionPtr p)
	{
		if(container_.find(k) != container_.end())
			throw AlreadyConnectedException();
		container_[k] = p;
	}

	virtual void detach(const Key& k)
	{
		if(container_.find(k) == container_.end())
			throw NotConnectedException();
		container_.erase(k);
	}

	ConnectionPtr get(const Key& k) const 
	{
		typename Container::const_iterator i = container_.find(k);
		if(i == container_.end())
			throw NotConnectedException();
		return i->second;
	}
	
	bool empty() const { return container_.empty(); }
	void clear() { container_.clear(); }

	/*
	void closeAll()
	{
		for(typename Connections::iterator i = container_.begin(); i != container_.end(); ++i)
			i->second->close();
		container_.clear();
	}
	*/

	unsigned int count() const { return container_.size(); }

	bool isConnected(ip::Address addr) const { return container_.find(addr) != container_.end(); }

	template <typename F> void apply(F f)
	{
		Container c(container_);
		for(typename Container::iterator i = c.begin(); i != c.end(); ++i)
			f(i->second);
	}


protected:

	Container container_;
};

} // namespace g2

#endif //G2NET_CONNECTIONS_HPP

