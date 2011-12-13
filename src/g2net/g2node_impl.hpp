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

#include "../io.hpp"
#include "types.hpp"
#include "ip.hpp"
#include "period.hpp"
#include "../g2packet.hpp"
#include "../g2nodeinfo.hpp"
#include "../g2connector.hpp"
#include "g2sequencesender.hpp"
#include "g2packetreceiver.hpp"
#include "g2node.hpp"

namespace g2 { class Neighbors; }

class G2NodeImpl: public G2Node, public boost::enable_shared_from_this<G2NodeImpl>
{
public:
	G2NodeImpl(G2Connector::Ptr, g2::Neighbors&);
	~G2NodeImpl();

	void close();
	void send(const g2::Packet& pk);
	void tick();
	void start();
	g2::NodeStats stats() const { return stats_; }
	g2::NodeInfo info() const { return myInfo_; }

private:
	void detachMe();
	void handlePacket(const g2::Packet&);
	void onSent(const bs::error_code& err);
	void updateQht();
	void onPacket(const g2::Packet&, const bs::error_code&);

	TcpSocketPtr pSock_;
	g2::Neighbors& neighbors_;
	std::time_t timestamp_;
	std::time_t startTime_;
	util::Period periodLNI_;
	util::Period periodPing_;
	g2::NodeInfo myInfo_;
	util::Period periodQHT_;
	std::time_t qhtTime_;
	g2::NodeStats stats_;
	G2SequenceSender sender_;
	G2PacketReceiver receiver_;
};

#endif //G2NODE_IMPL_HPP
