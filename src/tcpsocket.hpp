/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov <savthe@gmail.com>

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

#ifndef TCPSOCKET_HPP
#define TCPSOCKET_HPP

#include <stdexcept>

#include <boost/asio/ip/tcp.hpp>

class TcpSocket
{
public:
	typedef boost::asio::ip::tcp::socket SocketType;

	struct NotCreated: public std::logic_error
	{
		NotCreated(): std::logic_error("Socket is not created") {}
	};

	struct AlreadyCreated: public std::logic_error
	{
		AlreadyCreated(): std::logic_error("Socket is already created") {}
	};

	TcpSocket(): pSocket_(0) {}
	~TcpSocket();

	SocketType& Socket();
	void Create();
	bool Created() const { return pSocket_; }
	void Assign(TcpSocket&);
	void Close();

protected:
	SocketType* pSocket_;

private:
	TcpSocket(const TcpSocket&);
	TcpSocket& operator=(const TcpSocket&);
};

#endif //TCPSOCKET_HPP

