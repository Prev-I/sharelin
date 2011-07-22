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

#include <boost/bind.hpp>

#include "gate.hpp"
#include "director.hpp"
#include "log.hpp"
#include "gatekeeper_impl.hpp"

Gate::Gate(ba::io_service& io):
	acceptor_(io, ba::ip::tcp::v4())
{
}

Gate::~Gate()
{
	Shutdown();
}

void Gate::Start(unsigned int port)
{
	logger::bas << "Starting connection acceptor on port " << port << std::endl;

	ba::socket_base::reuse_address reuse(true);

	acceptor_.set_option(reuse);
	acceptor_.bind(ba::ip::tcp::endpoint(ba::ip::tcp::v4(), port));
	acceptor_.listen();

	StartAccept();

	logger::bas << "Accepting connections on port: " << port << std::endl;
}

void Gate::Push(Ip::Endpoint e)
{
	Gatekeeper::Ptr p(new GatekeeperImpl);
	gatekeepers_.Attach(p);
	p->Push(e);
}

void Gate::Detach(Gatekeeper::Ptr p)
{
	gatekeepers_.Detach(p);
}

void Gate::StartAccept()
{
	Gatekeeper::Ptr pGatekeeper(new GatekeeperImpl);
	acceptor_.async_accept(pGatekeeper->Socket(), boost::bind(&Gate::OnAccept, this, pGatekeeper, ba::placeholders::error));
}

void Gate::Shutdown()
{
	gatekeepers_.CloseAll();
}

void Gate::OnAccept(Gatekeeper::Ptr p, const bs::error_code& error)
{
	gatekeepers_.Attach(p);
	logger::bas << "Accepting incomming connection. Total gatekeepers: " << gatekeepers_.Count() << std::endl;
	p->Start();
	StartAccept();
}

