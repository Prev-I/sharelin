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

#include <boost/shared_ptr.hpp>
#include "types.hpp"
#include "ip.hpp"
#include <boost/function.hpp>
#include "g2packet.hpp"
#include <stdexcept>
#include "period.hpp"
#include "io.hpp"
#include "structures.hpp"
#include "gatekeeper.hpp"

class Discovery;
class NetClient;
class G2Node;
class Transceiver;
class Application;

class G2Net
{
	typedef boost::shared_ptr<NetClient> NetClientPtr;
	typedef boost::shared_ptr<G2Node> G2NodePtr;
	typedef boost::shared_ptr<Discovery> DiscoveryPtr;
	typedef boost::function3<void, const g2::Packet&, ip::Endpoint, ip::protocol::Type> PacketHandlerFunction;

public:
	class Error: public std::runtime_error
	{
		public:
		Error(const std::string& err): std::runtime_error(err) {}
	};

	G2Net(Application& app);
	void Start();
	void OnHub(ip::Endpoint endpoint);
	void Detach(ip::Endpoint ep);
	void OnMyIp(ip::Address addr);
	void OnPacket(const g2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void Dispatch(const g2::Packet& packet);
	ip::Endpoint RandomHub() const;
	void Send(const g2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void OnTimer();
	void Detach(Gatekeeper::Ptr);

	template <typename PacketHandler>
	void AddHandler(g2::PacketType packetType, PacketHandler handler)
	{
		handlers_[packetType].push_back(handler);
	}

	template <typename T>
	void DumpNodes(T iOut)
	{
		for(AddressedNodes::iterator i = hubs_.begin(); i != hubs_.end(); ++i)
			*iOut++ = i->second;
		for(AddressedNodes::iterator i = connectors_.begin(); i != connectors_.end(); ++i)
			*iOut++ = i->second;
	}
	NodeInfo SelfInfo();
	bool IsDirect();

	~G2Net();

private:
	typedef std::map< ip::Endpoint, G2NodePtr > AddressedNodes;
	typedef std::list <PacketHandlerFunction> HandlersContainer;
	typedef std::map<g2::PacketType, HandlersContainer> Handlers;

	void DefaultPacketHandler(const g2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void OnPacketQ2(const g2::Packet& packet, ip::Endpoint, ip::protocol::Type proto);
	void OnAccept(Gatekeeper::Ptr, const bs::error_code& error);
	void ConnectMoreHubs();

	Application& app_;
	AddressedNodes hubs_;
	AddressedNodes connectors_;
	ba::ip::tcp::acceptor acceptor_;
	ba::streambuf request_;
	ba::streambuf response_;
	NodeInfo selfInfo_;
	Transceiver* pTransceiver_;
	Handlers handlers_;
	int extcount_;
	Time::Period periodConnType_;
	Time::Period periodNodesTimer_;
	DiscoveryPtr pDiscovery_;
	std::set< Gatekeeper::Ptr > gatekeepers_;
};

#endif //G2NET_HPP
