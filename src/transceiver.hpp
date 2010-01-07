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

#ifndef TRANSCEIVER_HPP
#define TRANSCEIVER_HPP
#include "types.hpp"
#include "io.hpp"
#include "trinternals.hpp"

class G2Net;

class Transceiver
{
public:
	Transceiver(ba::io_service& io, G2Net& net, uint16 port);
	void Send(EndpointV4 endpoint, const G2Packet& packet);

private:
	void OnTimer();
	void Dispatch();

	enum {MAX_BUFFER_SIZE = 1024};
	char receiveBuffer_[MAX_BUFFER_SIZE];

	char sendBuffer_[UDP_MTU];

	ba::ip::udp::endpoint sender_;
	ba::ip::udp socket_;
	ba::io_service& io_;
	ba::deadline_timer timer_;
	G2Net& g2net_;

	DepartureCache departure_;
	ArrivalCache arrival_;
	bool sending_;
};

#endif //TRANSCEIVER_HPP
