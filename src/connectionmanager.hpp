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

#ifndef CONNECTIONMANAGER_HPP
#define CONNECTIONMANAGER_HPP

#include <map>
#include <algorithm>
#include <stdexcept>

#include <boost/noncopyable.hpp>

template <typename ConnectionPtr>
class ConnectionManager: public boost::noncopyable
{
public:

	struct AlreadyConnectedException: public std::logic_error
	{
		AlreadyConnectedException(): std::logic_error("Already connected") {}
	};

	struct NotConnectedException: public std::logic_error
	{
		NotConnectedException(): std::logic_error("Host is not connected") {}
	};

	virtual void attach(ConnectionPtr p)
	{
		const ip::Address addr = p->endpoint().address;
		if(connections_.find(addr) != connections_.end())
			throw AlreadyConnectedException();
		connections_[addr] = p;
	}

	virtual void detach(ConnectionPtr p)
	{
		const ip::Address addr = p->endpoint().address;
		if(connections_.find(addr) == connections_.end())
			throw NotConnectedException();
		connections_.erase(addr);
	}

	ConnectionPtr get(ip::Address addr) const 
	{
		typename Connections::const_iterator i = connections_.find(addr);
		if(i == connections_.end())
			throw NotConnectedException();
		return i->second;
	}

	void closeAll()
	{
		for(typename Connections::iterator i = connections_.begin(); i != connections_.end(); ++i)
			i->second->close();
		connections_.clear();
	}

	unsigned int count() const { return connections_.size(); }

	template <typename T> void dump(T begin)
	{
		for(typename Connections::iterator i = connections_.begin(); i != connections_.end(); ++i)
			*begin++ = i->second;
	}

	bool isConnected(ip::Address addr) const { return connections_.find(addr) != connections_.end(); }

protected:
	typedef std::map<ip::Address, ConnectionPtr> Connections;

	template <typename F> void apply(F f)
	{
		Connections tmp(connections_);
		for(typename Connections::iterator i = tmp.begin(); i != tmp.end(); ++i)
			f(i->second);
	}

	Connections connections_;

};

#endif //CONNECTIONMANAGER_HPP

