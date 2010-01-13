#include "webuiclient.hpp"
#include "g2net.hpp"

WebUIClient::WebUIClient(ba::io_service& io, WebUIServer& server):
	socket_(io), server_(server)
{
}

