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

#ifndef G2NODE_IMPL_HPP
#define G2NODE_IMPL_HPP

#include <vector>
#include <queue>
#include <ctime>
#include <memory>

#include <boost/enable_shared_from_this.hpp>

#include "io.hpp"
#include "types.hpp"
#include "ip.hpp"
#include "period.hpp"
#include "g2packet.hpp"
#include "g2nodeinfo.hpp"
#include "g2connector.hpp"
#include "g2packetsender.hpp"
#include "g2packetreceiver.hpp"
#include "g2node.hpp"

class G2NodeState;

class G2NodeImpl: public G2Node, public boost::enable_shared_from_this<G2NodeImpl>
{
public:

	G2NodeImpl(G2Connector::Ptr);
	void Close();
	void Send(const G2::Packet& pk);
	void OnTimer();
	void Start();
	G2::NodeStats Stats() const { return stats_; }
	G2::NodeInfo Info() const { return myInfo_; }
	void connect(ip::Endpoint);

private:
	friend class G2NodeState;
	void UpdateLNI();
	void DetachMe();
	void HandlePacket(const G2::Packet&);
	void ExtractHubs(const std::string& strHubs);
	void onSent(const bs::error_code& err);
	void UpdateQHT();
	void ResetQHT();
	void SendQHT();
	void OnPacketPO(const G2::Packet&);
	void Ping();
	void onPacket(const G2::Packet&, const bs::error_code&);

	TcpSocketPtr pSocket_;
	std::time_t timestamp_;
	std::time_t startTime_;
	util::Period periodLNI_;
	util::Period periodPing_;
	G2::NodeInfo myInfo_;
	std::queue<G2::Packet> dispatchQueue_;
	util::Period periodQHT_;
	std::time_t qhtTime_;
	bool closed_;
	G2::NodeStats stats_;
	G2PacketSender sender_;
	G2PacketReceiver receiver_;
};

#endif //G2NODE_IMPL_HPP
