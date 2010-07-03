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

#ifndef G2NODE_HPP
#define G2NODE_HPP

#include "io.hpp"
#include "types.hpp"
#include <vector>
#include <ctime>
#include "period.hpp"
#include <queue>
#include "ip.hpp"
#include "period.hpp"
#include "g2packet.hpp"
#include "g2nodeinfo.hpp"
#include <boost/enable_shared_from_this.hpp>

class G2Node: public boost::enable_shared_from_this<G2Node>
{
public:
	enum StatusType {CONNECT, HANDSHAKE, G2, CLOSED};
	G2Node(ip::Endpoint e);
	~G2Node();
	G2::NodeInfo Info();
	void Close();
	void Send(const g2::Packet& pk);
	StatusType Status() const { return status_; }
	void OnTimer();
	void Connect();

private:
	void OnConnected(const bs::error_code& err);
	void OnGreetingSent(const bs::error_code& err);
	void OnGreetingResponse(const bs::error_code& err);
	void OnG2Connected(const bs::error_code& err);
	void UpdateLNI();
	void DetachMe();
	void OnControlByte(const bs::error_code& err);
	void OnPacketHeader(const bs::error_code& err);
	void OnPayload(const bs::error_code& err);
	void HandlePacket();
	void ReadPacket();
	void ExtractHubs(const std::string& strHubs);
	void OnPacketSent(const bs::error_code& err);
	void SendPackets();
	void UpdateQHT();
	void ResetQHT();
	void SendQHT();

	enum {BUFFER_SIZE = 100 * 1024};
	enum {LNI_EXPIRE = 120};
	enum {CONNECT_EXPIRE = 5};

	ba::ip::tcp::socket socket_;
	bool g2mode_;
	ba::streambuf response_;
	ba::streambuf request_;
	std::vector<char> g2buffer_;
	std::vector<char> rawPacket_;
	std::time_t lniTime_;
	std::time_t startTime_;
	Time::Period periodLNI_;
	G2::NodeInfo myInfo_;
	std::queue<g2::Packet> dispatchQueue_;
	std::vector<byte> packetBuf_;
	StatusType status_;
	Time::Period periodQHT_;
	std::time_t qhtTime_;
};

#endif //G2NODE_HPP
