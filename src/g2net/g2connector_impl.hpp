/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov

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

#ifndef G2HANDSHAKE_HPP
#define G2HANDSHAKE_HPP

#include <boost/shared_ptr.hpp>
#include <boost/enable_shared_from_this.hpp>

#include "g2connector.hpp"
#include "../io.hpp"
#include "ip.hpp"

class G2ConnectorImpl: public G2Connector, public boost::enable_shared_from_this<G2ConnectorImpl>
{
public:
	G2ConnectorImpl();
	~G2ConnectorImpl();
	void start(ip::Endpoint);
	TcpSocketPtr releaseSocket() { return pSocket_; }
	ip::Endpoint endpoint() const { return endpoint_; }
	bool connecting() const { return connecting_; }
	std::string agent() const { return agent_; }
	void close();

private:
	void onConnected(const bs::error_code& err);
	void onGreetingSent(const bs::error_code& err);
	void onGreetingResponse(const bs::error_code& err);
	void onG2Connected(const bs::error_code& err);
	void onTimeout(const bs::error_code& err);
	void onSocketError(const bs::error_code& err);
	void detachMe();
	void handleReply();

	TcpSocketPtr pSocket_;
	ba::deadline_timer timer_;
	ba::streambuf request_;
	ba::streambuf reply_;
	bool connecting_;
	bool closed_;
	ip::Endpoint endpoint_;
	std::string agent_;
};

#endif //G2HANDSHAKE_HPP

