#include "netclient.hpp"
#include "g2net.hpp"

NetClient::NetClient(ba::io_service& io, G2Net& net):
	socket_(io), net_(net)
{
}

