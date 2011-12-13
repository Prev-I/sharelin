/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov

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

#ifndef G2NODE_HPP
#define G2NODE_HPP

#include <string>

#include <boost/shared_ptr.hpp>

#include "../g2packet.hpp"
#include "../g2nodeinfo.hpp"
#include "ip.hpp"

class G2Node
{
public:
	typedef boost::shared_ptr<G2Node> Ptr;
	virtual ~G2Node() {} 

	virtual void close() = 0;
	virtual void send(const g2::Packet& pk) = 0;
	virtual void tick() = 0;
	virtual void start() = 0;
	virtual g2::NodeStats stats() const = 0;
	virtual g2::NodeInfo info() const = 0;
};

#endif //G2NODE_HPP
