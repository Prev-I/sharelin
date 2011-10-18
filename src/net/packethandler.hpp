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

#ifndef PACKETHANDLER_HPP
#define PACKETHANDLER_HPP

#include "ip.hpp"
#include "../g2packet.hpp"

class PacketHandler
{
public:
	void handle(const g2::Packet&, ip::Endpoint, ip::protocol::Type);

private:
	void onPacketQ2(const g2::Packet&, ip::Endpoint, ip::protocol::Type);
	void onPacketKHL(const g2::Packet&, ip::Endpoint, ip::protocol::Type);
};

#endif //PACKETHANDLER_HPP

