/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#ifndef G2NET_HPP
#define G2NET_HPP

#include "io.hpp"
#include "hubcache.hpp"
#include <boost/shared_ptr.hpp>
#include "types.hpp"
#include "net.hpp"

class Discovery;
class NetClient;
class G2Node;
class Transceiver;

namespace G2
{
	class Packet;
}

class G2Net
{
	typedef boost::shared_ptr<NetClient> NetClientPtr;
	typedef boost::shared_ptr<Discovery> DiscoveryPtr;
	typedef boost::shared_ptr<G2Node> G2NodePtr;

public:
	G2Net(ba::io_service& io, const ba::ip::tcp::endpoint& endpoint);
	void OnG2Hub(G2NodePtr p);
	void Detach(Net::Endpoint ep);
	void OnMyIp(Net::IpAddress ip);
	void OnPacket(const G2::Packet& packet, Net::Endpoint ep);
	template <typename T>
		void DumpNodes(T iOut)
		{
			for(AddressedNodes::iterator i = g2hubs_.begin(); i != g2hubs_.end(); ++i)
				*iOut++ = i->second;
			for(AddressedNodes::iterator i = g2connectors_.begin(); i != g2connectors_.end(); ++i)
				*iOut++ = i->second;
		}
	NodeInfo SelfInfo();

	HubCache hubCache;
	~G2Net();

private:
	typedef std::map<Net::Endpoint, G2NodePtr> AddressedNodes;
	void OnTimer();
	void OnAccept(NetClientPtr pClient, const bs::error_code& error);
	void ConnectMoreHubs();

	AddressedNodes g2hubs_;
	AddressedNodes g2connectors_;
	ba::io_service& io_;
	ba::ip::tcp::acceptor acceptor_;
	ba::deadline_timer timer_;
	DiscoveryPtr pDiscovery_;
	ba::streambuf request_;
	ba::streambuf response_;
	NodeInfo selfInfo_;
	Transceiver* pTransceiver_;
};

#endif //G2NET_HPP
