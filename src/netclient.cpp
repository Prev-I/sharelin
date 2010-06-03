#include "netclient.hpp"
#include "g2net.hpp"

NetClient::NetClient(ba::io_service& io):
	socket_(io)
{
}

