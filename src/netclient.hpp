#ifndef NETCLIENT_HPP
#define NETCLIENT_HPP

#include "io.hpp"
#include "boost/enable_shared_from_this.hpp"

class NetClient: public boost::enable_shared_from_this<NetClient>
{
	public:
		NetClient(ba::io_service& io);
		ba::ip::tcp::socket& Socket() { return socket_; }

	private:
		ba::ip::tcp::socket socket_;
};

#endif //NETCLIENT_HPP
