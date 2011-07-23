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
#include <list>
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
#include "director.hpp"

class Director;
class Transceiver;

namespace G2 { class Packet; }

class G2Net
{
	typedef boost::function3<void, const G2::Packet&, ip::Endpoint, ip::protocol::Type> PacketHandlerFunction;

public:
	G2Net(Director* pDirector);
	~G2Net();

	void Start();
	void OnHubConnected(G2Connector::Ptr);
	void Detach(G2Connector::Ptr);
	void Detach(NodePtr);
	void OnPacket(const G2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void Dispatch(const G2::Packet& packet);
	void Send(const G2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void OnTimer();
	void Shutdown();
	ip::Endpoint RandomNeighbor() const;
	ip::Endpoint SelfEndpoint() const { return endpoint_; }
	bool IsNeighbor(ip::Address) const;
	bool IsFirewalled() const;
	void AddHandler(G2::PacketType packetType, PacketHandlerFunction handler);

	template <typename T>
	void CopyHubs(T iOut) const
	{
		for(Nodes::const_iterator i = hubs_.begin(); i != hubs_.end(); ++i)
			*iOut++ = i->second;
	}

	template <typename T>
	void CopyHandshakes(T begin) const
	{
		pConnectors_->Dump(begin);

	}

private:
	typedef std::map<ip::Address, NodePtr> Nodes;
	typedef std::list <PacketHandlerFunction> HandlersContainer;
	typedef std::map<G2::PacketType, HandlersContainer> Handlers;
	typedef ConnectionManager<G2Connector> G2Connectors;

	void DefaultPacketHandler(const G2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void OnPacketQ2(const G2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void OnPacketPUSH(const G2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void OnAccept(Gatekeeper::Ptr, const bs::error_code& error);
	void ConnectRandomHub();
	void PingHost(ip::Endpoint);
	void CheckFirewall(ip::Address);

	Director* pDirector_;
	Nodes hubs_;
	//Handshakes handshakes_;
	std::auto_ptr<Transceiver> pTransceiver_;
	Handlers handlers_;
	unsigned int extcount_;
	ip::Endpoint endpoint_;
	std::time_t tsFirewall_;
	Time::Period periodNodesTimer_;
	Time::Period periodConnect_;
	std::auto_ptr<G2Connectors> pConnectors_;
};

#endif //G2NET_HPP
