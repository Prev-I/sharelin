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

#ifndef GATEKEEPER_HPP
#define GATEKEEPER_HPP

#include "io.hpp"
#include "boost/enable_shared_from_this.hpp"
#include <string>
#include "ip.hpp"
#include <iostream>

class Application;

class Gatekeeper: public boost::enable_shared_from_this<Gatekeeper>
{
public:
	typedef boost::shared_ptr< Gatekeeper > Ptr;
	Gatekeeper(Application& app);
	ba::ip::tcp::socket& Socket() { return *pSock_; }
	TcpSocketPtr GetSocketPtr() const { return pSock_; }
	ip::Endpoint Address() const { return endpoint_; }
//	const ba::streambuf& GetBuffer() const { return request_; }
	void Start();
	void Close() { timer_.cancel(); pSock_->close(); }
	template<typename T>
	void CopyRequest(T& out) const
	{
		std::copy(buffer_.begin(), buffer_.end(), out);
	}

private:
	void OnData(const bs::error_code& err);
	void Timeout(const bs::error_code& err);
	void DetachMe();
	void Handle();
	Application& app_;
	TcpSocketPtr pSock_;
	ba::deadline_timer timer_;
	ba::streambuf request_;
	std::string buffer_;
	ip::Endpoint endpoint_;
};

#endif //GATEKEEPER_HPP
