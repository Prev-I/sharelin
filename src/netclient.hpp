#ifndef NETCLIENT_HPP
#define NETCLIENT_HPP

#include "io.hpp"

class G2Net;

class NetClient
{
	public:
		NetClient(ba::io_service& io, G2Net& net);
		ba::ip::tcp::socket& Socket() { return socket_; }

	private:
		ba::ip::tcp::socket socket_;
		G2Net& net_;
};

#endif //NETCLIENT_HPP
