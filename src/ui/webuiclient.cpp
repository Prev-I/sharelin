#include "webuiclient.hpp"
#include "webuiserver.hpp"

WebUIClient::WebUIClient(ba::io_service& io, WebUIServer& server):
	socket_(io), server_(server)
{
}

