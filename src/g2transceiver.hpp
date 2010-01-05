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

#ifndef G2TRANSCEIVER_HPP
#define G2TRANSCEIVER_HPP
#include "types.h"
#include "period.h"
#include <ctime>
#include "io.hpp"

class G2Packet;
class NetManager;
const int MTU = 512;

//struct bad_packet {};
class G2Transceiver
{
public:
	G2Transceiver(ba::io_service& io, uint16 port);
	void Send(EndpointV4 endpoint, const G2Packet& packet);

private:
	typedef std::map<uint16, UdpPacket> PacketsCache;
	PacketsCache packetsIn_;
	enum {MAX_BUFFER_SIZE = 1024};
	char buffer_[MAX_BUFFER_SIZE];
	ba::ip::udp::endpoint sender_;
	ba::ip::udp socket_;
	ba::io_service& io_;
	ba::deadline_timer timer_;
};

#endif //G2TRANSCEIVER_HPP
