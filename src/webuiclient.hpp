#ifndef WEBUICLIENT_HPP
#define WEBUICLIENT_HPP

#include "io.hpp"
#include "boost/enable_shared_from_this.hpp"
#include <string>

class WebUIServer;
class UIPort;

class WebUIClient: public boost::enable_shared_from_this<WebUIClient>
{
	public:
		WebUIClient(ba::io_service& io, WebUIServer& server, UIPort& uiport);
		ba::ip::tcp::socket& Socket() { return socket_; }
		void Start();

	private:
		void OnContent(const bs::error_code& err);
		void OnHeader(const bs::error_code& err);
		void OnRequest();
		void DetachMe();
		void HandleCommand();

		enum {REQUEST_SIZE = 16 * 1024};
		ba::ip::tcp::socket socket_;
		WebUIServer& server_;
		UIPort& uiport_;

		
		ba::streambuf request_;
		ba::streambuf response_;
		bool keepAlive_;
		std::string object_;

		std::string webuiRoot_;
};

#endif //WEBUICLIENT_HPP
