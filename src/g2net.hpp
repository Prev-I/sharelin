/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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
 
#include <stdexcept>
#include <ctime>
#include <memory>
#include <vector>

#include <boost/shared_ptr.hpp>
#include <boost/function.hpp>

#include "types.hpp"
#include "ip.hpp"
#include "period.hpp"
#include "io.hpp"
#include "g2packet/packettype.hpp"
#include "netfwd.hpp"
#include "connectionmanager.hpp"
#include "g2net/g2connector.hpp"
#include "gatekeeper.hpp"
#include "app.hpp"
#include "g2net/g2node.hpp"
#include "g2packet.hpp"

class Transceiver;
class HubCache;
class Discovery;
class PacketHandler;
namespace g2 {
	class Neighbors;
}

class G2Net
{
public:
	typedef std::vector <ip::Endpoint> Endpoints;

	G2Net();
	~G2Net();

	void Start();
	void OnHubConnected(G2Connector::Ptr);
	void Detach(G2Connector::Ptr);
	void onPacket(const g2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void dispatch(const g2::Packet& packet) const;
	void sendTcp(ip::Address, const g2::Packet&) const;
	void sendUdp(ip::Endpoint, const g2::Packet& packet);
	void OnTimer();
	void Shutdown();
	ip::Endpoint randomNeighborHub() const;
	ip::Endpoint randomHub() const;
	ip::Endpoint selfEndpoint() const { return endpoint_; }
	bool isConnected(ip::Address) const;
	bool firewalled() const;
	bool online() const;
	void selfAddress(ip::Address);
	void discovered(ip::Endpoint, std::time_t);
	void debug();
	Endpoints getNeighbors() const;
	Endpoints getConnectors() const;

	g2::NodeInfoEx getNeighborInfo(ip::Address) const;
	g2::ConnectorInfo getConnectorInfo(ip::Address) const;

	void onPacketPUSH(const g2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void onPacketPO(const g2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);

private:
	typedef ConnectionManager<G2Connector::Ptr> G2Connectors;

	void OnAccept(Gatekeeper::Ptr, const bs::error_code& error);
	void ConnectRandomHub();
	void PingHost(ip::Endpoint);
	void testFirewall();

	//Handshakes handshakes_;
	std::auto_ptr<Transceiver> pTransceiver_;
	bool firewalled_;
	ip::Endpoint endpoint_;
	std::time_t tsFirewall_;
	util::Period periodNodesTimer_;
	util::Period periodConnect_;
	std::auto_ptr <G2Connectors> pConnectors_;
	std::auto_ptr <HubCache> pHubCache_;
	std::auto_ptr <Discovery> pDiscovery_;
	std::auto_ptr <PacketHandler> pHandler_;
	std::auto_ptr <g2::Neighbors> pNeighbors_;

};

#endif //G2NET_HPP
