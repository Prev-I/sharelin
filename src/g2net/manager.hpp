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

#ifndef G2NET_MANAGER_HPP
#define G2NET_MANAGER_HPP

#include <stdexcept>
#include <ctime>
#include <memory>
#include <vector>

#include <boost/shared_ptr.hpp>
#include <boost/function.hpp>

#include "types.hpp"
#include "ip.hpp"
#include "period.hpp"
#include "../io.hpp"
#include "../netfwd.hpp"
#include "../connectionmanager.hpp"
#include "g2connector.hpp"
#include "../gatekeeper.hpp"
#include "g2node.hpp"
#include "../g2packet.hpp"

namespace g2 {

class Neighbors;
class Transceiver;
class Discovery;
class HubCache;
class PacketHandler;
class FirewallDetector;

class Manager
{
public:
	typedef ConnectionManager<Connector::Ptr> Connectors;

	Manager();
	~Manager();

	void start();
	void hubConnected(Connector::Ptr);
	void detach(Connector::Ptr);
	void dispatch(const g2::Packet& packet) const;
	void sendTcp(ip::Address, const g2::Packet&) const;
	void sendUdp(ip::Endpoint, const g2::Packet& packet);
	void tick();
	void shutdown();
	ip::Endpoint selfEndpoint() const { return endpoint_; }
	bool isConnected(ip::Address) const;
	bool firewalled() const;
	void selfAddress(ip::Address);
	void touch(ip::Endpoint, std::time_t);
	void debug();

	void onPacketPO(const g2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);

	Connectors* connectors() const;
	Neighbors* neighbors() const;
	Transceiver* transceiver() const;
	PacketHandler* packetHandler() const;
	HubCache* hubCache() const;

private:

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
	std::auto_ptr <Connectors> pConnectors_;
	std::auto_ptr <HubCache> pHubCache_;
	std::auto_ptr <Discovery> pDiscovery_;
	std::auto_ptr <PacketHandler> pHandler_;
	std::auto_ptr <Neighbors> pNeighbors_;
	std::auto_ptr <FirewallDetector> pFirewallDetector_;

};

} // namespace g2

#endif // G2NET_MANAGER_HPP

