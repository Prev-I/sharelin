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

#ifndef G2_HUBS_HPP
#define G2_HUBS_HPP

#include <cstddef>
#include <map>

#include "g2node.hpp"
#include "ip.hpp"
#include "connections.hpp"

namespace g2 {

class Manager;

class Hubs
{
public:
	typedef Connections<ip::Address, G2Node::Ptr> Nodes;
	typedef Nodes::iterator iterator;
	typedef Nodes::const_iterator const_iterator;

	Hubs(Manager&);
	void shutdown();
	void attach(G2Node::Ptr);
	void detach(G2Node::Ptr);
	void tick();

	iterator begin() { return nodes_.begin(); }
	iterator end() { return nodes_.end(); }
	const_iterator begin() const { return nodes_.begin(); }
	const_iterator end() const { return nodes_.end(); }

	std::size_t count() const { return nodes_.count(); }
	bool isConnected(ip::Address addr) const;
	G2Node::Ptr get(ip::Address) const;
	ip::Endpoint randomHub() const;
	void dispatch(const Packet&); 
	void send(ip::Address, const Packet&);
	void onPacket(const g2::Packet&, const ip::Endpoint&);

private:
	Manager& manager_;
	Nodes nodes_;
};

} // namespace g2

#endif //G2_NEIGHBORS_HPP

