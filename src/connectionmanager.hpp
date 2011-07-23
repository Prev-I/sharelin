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

#include <set>
#include <algorithm>

#include <boost/shared_ptr.hpp>
#include <boost/noncopyable.hpp>

template <typename ConnectionType>
class ConnectionManager: public boost::noncopyable
{
public:
	typedef boost::shared_ptr<ConnectionType> ConnectionPtr;

	void Attach(ConnectionPtr p)
	{
		connections_.insert(p);
	}

	void Detach(ConnectionPtr p)
	{
		connections_.erase(p);
	}

	void CloseAll()
	{
		for(typename Connections::iterator i = connections_.begin(); i != connections_.end(); ++i)
			(*i)->Close();
		connections_.clear();
	}

	unsigned int Count() const
	{
		return connections_.size();
	}

	template <typename T>
	void Dump(T begin)
	{
		std::copy(connections_.begin(), connections_.end(), begin);
	}

	bool IsConnected(ip::Address addr) const
	{
		for(typename Connections::const_iterator i = connections_.begin(); i != connections_.end(); ++i)
			if((*i)->GetEndpoint().address == addr) return true;
		return false;
	}

protected:
	typedef std::set<ConnectionPtr> Connections;
	Connections connections_;

};

#endif //CONNECTIONMANAGER_HPP

