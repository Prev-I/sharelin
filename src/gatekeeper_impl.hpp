/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#ifndef GATEKEEPERIMPL_HPP
#define GATEKEEPERIMPL_HPP

#include <vector>

#include "gatekeeper.hpp"

class Gate;

class GatekeeperImpl: public Gatekeeper, public boost::enable_shared_from_this<GatekeeperImpl>
{
public:
	GatekeeperImpl(Gate*);
	~GatekeeperImpl();
	void Push(ip::Endpoint);
	ba::ip::tcp::socket& Socket() { return *pSock_; }
	ip::Endpoint GetEndpoint() const { return endpoint_; }
	TcpSocketPtr ReleaseSocket() { return pSock_; }
	void Start();
	void close(); 
	const std::string& Message() const { return message_; }

private:
	void OnData(const bs::error_code& err, std::size_t);
	void OnConnected(const bs::error_code& err);
	void OnGreetingSent(const bs::error_code& err);
	void Timeout(const bs::error_code& err);
	void DetachMe();
	void Handle();
	void BufferToMessage();
	void ReadSome();
	void HandleMessage();

	enum {BUFFER_SIZE = 16 * 1024};

	Gate* pGate_;
	TcpSocketPtr pSock_;
	ba::deadline_timer timer_;
	std::string message_;
	ip::Endpoint endpoint_;
	ba::streambuf buffer_;
	bool closed_;
};

#endif //GATEKEEPERIMPL_HPP
