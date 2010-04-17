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
#include <boost/function.hpp>
#include "g2packet.hpp"
#include <stdexcept>
#include "period.hpp"

class Discovery;
class NetClient;
class G2Node;
class Transceiver;

class G2Net
{
	typedef boost::shared_ptr<NetClient> NetClientPtr;
	typedef boost::shared_ptr<Discovery> DiscoveryPtr;
	typedef boost::shared_ptr<G2Node> G2NodePtr;
	typedef boost::function3<void, const G2::Packet&, Net::Endpoint, Net::Protocol::Type> PacketHandlerFunction;

public:
	class Error: public std::runtime_error
	{
		public:
		Error(const std::string& err): std::runtime_error(err) {}
	};

	G2Net(ba::io_service& io, const ba::ip::tcp::endpoint& endpoint);
	void OnHub(Net::Endpoint endpoint);
	void Detach(Net::Endpoint ep);
	void OnMyIp(Net::IpAddress ip);
	void OnPacket(const G2::Packet& packet, Net::Endpoint ep, Net::Protocol::Type proto);
	void Dispatch(const G2::Packet& packet);
	Net::Endpoint RandomHub() const;
	void DefaultPacketHandler(const G2::Packet& packet, Net::Endpoint ep, Net::Protocol::Type proto);
	void Send(const G2::Packet& packet, Net::Endpoint ep, Net::Protocol::Type proto);

	template <typename PacketHandler>
	void AddHandler(G2::PacketType::Type packetType, PacketHandler handler)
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

	HubCache hubCache;
	~G2Net();

private:
	typedef std::map<Net::Endpoint, G2NodePtr> AddressedNodes;
	typedef std::list <PacketHandlerFunction> HandlersContainer;
	typedef std::map<G2::PacketType::Type, HandlersContainer> Handlers;

	void OnTimer();
	void OnAccept(NetClientPtr pClient, const bs::error_code& error);
	void ConnectMoreHubs();

	AddressedNodes hubs_;
	AddressedNodes connectors_;
	ba::io_service& io_;
	ba::ip::tcp::acceptor acceptor_;
	ba::deadline_timer timer_;
	DiscoveryPtr pDiscovery_;
	ba::streambuf request_;
	ba::streambuf response_;
	NodeInfo selfInfo_;
	Transceiver* pTransceiver_;
	Handlers handlers_;
	int extcount_;
	Time::Period periodConnType_;
	Time::Period periodNodesTimer_;
};

#endif //G2NET_HPP
