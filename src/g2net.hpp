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
#include <set>
#include <deque>
#include <ctime>
#include <memory>

#include <boost/shared_ptr.hpp>
#include <boost/function.hpp>

#include "types.hpp"
#include "ip.hpp"
#include "period.hpp"
#include "io.hpp"
#include "g2packet/packettype.hpp"
#include "netfwd.hpp"
#include "connectionmanager.hpp"
#include "g2connector.hpp"
#include "gatekeeper.hpp"
#include "app.hpp"
#include "g2node.hpp"

class Transceiver;

namespace G2 { class Packet; }

class G2Net
{
	typedef std::deque <ip::Endpoint> FreshHubs;

public:
	G2Net();
	~G2Net();

	void Start();
	void OnHubConnected(G2Connector::Ptr);
	void Detach(G2Connector::Ptr);
	void Detach(G2Node::Ptr);
	void OnPacket(const G2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void Dispatch(const G2::Packet& packet);
	void sendTcp(ip::Address, const G2::Packet&);
	void Send(const G2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void OnTimer();
	void Shutdown();
	ip::Endpoint RandomNeighbor() const;
	ip::Endpoint selfEndpoint() const { return endpoint_; }
	bool isNeighbor(ip::Address) const;
	bool firewalled() const;
	bool online() const { return !hubs_.empty(); }
	void selfAddress(ip::Address);
	void discovered(ip::Endpoint);

	void onPacketPUSH(const G2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void onPacketPO(const G2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);

	template <typename T> void CopyHubs(T iOut) const
	{
		for(Nodes::const_iterator i = hubs_.begin(); i != hubs_.end(); ++i)
			*iOut++ = i->second;
	}

	template <typename T> void CopyHandshakes(T begin) const
	{
		pConnectors_->Dump(begin);

	}

	template <typename T> void getNeighbors(T begin) const
	{
		for(Nodes::const_iterator i = hubs_.begin(); i != hubs_.end(); ++i)
			*begin++ = i->second->info().endpoint;
	}
	
	template <typename T> void getFreshHubs(T begin, std::size_t maxHubs) const
	{
		for(FreshHubs::const_iterator i = fresh_.begin(); maxHubs-- && i != fresh_.end(); ++i)
			*begin++ = *i;
	}

private:
	typedef std::map<ip::Address, G2Node::Ptr> Nodes;
	typedef ConnectionManager<G2Connector> G2Connectors;


	void OnAccept(Gatekeeper::Ptr, const bs::error_code& error);
	void ConnectRandomHub();
	void PingHost(ip::Endpoint);
	void testFirewall();

	Nodes hubs_;
	//Handshakes handshakes_;
	std::auto_ptr<Transceiver> pTransceiver_;
	bool firewalled_;
	ip::Endpoint endpoint_;
	std::time_t tsFirewall_;
	util::Period periodNodesTimer_;
	util::Period periodConnect_;
	std::auto_ptr<G2Connectors> pConnectors_;
	FreshHubs fresh_;
};

#endif //G2NET_HPP
