#ifndef WEBUICLIENT_HPP
#define WEBUICLIENT_HPP

#include "io.hpp"
#include "boost/enable_shared_from_this.hpp"

class WebUIServer;

class WebUIClient: public boost::enable_shared_from_this<WebUIClient>
{
	public:
		WebUIClient(ba::io_service& io, WebUIServer& server);
		ba::ip::tcp::socket& Socket() { return socket_; }

	private:
		ba::ip::tcp::socket socket_;
		WebUIServer& server_;
};

#endif //WEBUICLIENT_HPP
