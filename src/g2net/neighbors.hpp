/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009-2011  Andrey Stroganov <savthe@gmail.com>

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

#ifndef G2_NEIGHBORS_HPP
#define G2_NEIGHBORS_HPP

#include <cstddef>
#include <map>

#include "g2node.hpp"
#include "ip.hpp"
#include "connections.hpp"

namespace g2 {

class Manager;

class Neighbors
{
public:
	typedef Connections<ip::Address, G2Node::Ptr> Nodes;
	typedef Nodes::iterator iterator;
	typedef Nodes::const_iterator const_iterator;

	Neighbors(Manager&);
	void shutdown();
	void attach(G2Node::Ptr);
	void detach(G2Node::Ptr);
	void tick();

	iterator begin() { return hubs_.begin(); }
	iterator end() { return hubs_.end(); }
	const_iterator begin() const { return hubs_.begin(); }
	const_iterator end() const { return hubs_.end(); }

	std::size_t count() const { return hubs_.count(); }
	bool isConnected(ip::Address addr) const;
	G2Node::Ptr get(ip::Address) const;
	ip::Endpoint randomHub() const;
	void dispatch(const Packet&); 
	void send(ip::Address, const Packet&);
	void onPacket(const g2::Packet&, const ip::Endpoint&);

	template <typename T> void dump(T out) const
	{
		for(Nodes::const_iterator i = hubs_.begin(); i != hubs_.end(); ++i)
			*out++ = *i;
	}

private:
	Manager& manager_;
	Nodes hubs_;
};

} // namespace g2

#endif //G2_NEIGHBORS_HPP

