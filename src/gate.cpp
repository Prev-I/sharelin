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
#include "app.hpp"
#include "verb.hpp"
#include "gatekeeper_impl.hpp"
#include "downloadmanager.hpp"
#include "uploadmanager.hpp"
#include "debug.hpp"

Gate::Gate():
	acceptor_(app::io(), ba::ip::tcp::v4())
{
}

Gate::~Gate()
{
	shutdown();
}

void Gate::debug()
{
#ifdef DEBUG
	std::cout << "Gate debug: " << std::endl;
	std::cout << "Gatekeeper::instances = " << Gatekeeper::instances << std::endl;
	std::cout << "Accpetor::is_open() = " << acceptor_.is_open() << std::endl;
#endif
}

void Gate::start()
{
	const uint port = app::settings()->net.listenPort;

	verb1::net << "Starting connection acceptor on port " << port << std::endl;

	ba::socket_base::reuse_address reuse(true);

	acceptor_.set_option(reuse);
	acceptor_.bind(ba::ip::tcp::endpoint(ba::ip::tcp::v4(), port));
	acceptor_.listen();

	startAccept();
}

void Gate::onGiv(Gatekeeper::Ptr p)
{
	verb2::net << "Got GIV request from " << p->GetEndpoint() << std::endl;
	try
	{
		app::downloads()->onGiv(p->ReleaseSocket(), p->GetEndpoint(), p->Message());
	}
	catch(std::exception& e)
	{
		verb2::net << "Couldn't accept GIV request from " << p->GetEndpoint() << " => " << e.what() << std::endl;
	}
}

void Gate::onGet(Gatekeeper::Ptr p)
{
	verb2::net << "Got GET request from " << p->GetEndpoint() << std::endl;
	try
	{
		app::uploads()->onGet(p->ReleaseSocket(), p->GetEndpoint(), p->Message());
	}
	catch(std::exception& e)
	{
		verb2::net << "Couldn't accept GET request from " << p->GetEndpoint() << " => " << e.what() << std::endl;
	}
}

void Gate::push(ip::Endpoint e)
{
	verb2::net << "Initiating GIV to " << e << std::endl;
	Gatekeeper::Ptr p(new GatekeeperImpl(this));
	gatekeepers_.Attach(p);
	p->Push(e);
}

void Gate::detach(Gatekeeper::Ptr p)
{
	verb2::net << "Detaching gatekeeper " << p->GetEndpoint() << std::endl;
	gatekeepers_.Detach(p);
}

void Gate::startAccept()
{
	Gatekeeper::Ptr pGatekeeper(new GatekeeperImpl(this));
	verb2::net << "Waiting for new connection. Id: " << pGatekeeper.get() << std::endl;
	acceptor_.async_accept(pGatekeeper->Socket(), boost::bind(&Gate::onAccept, this, pGatekeeper, ba::placeholders::error));
}

void Gate::shutdown()
{
	acceptor_.cancel();
	gatekeepers_.CloseAll();
}

void Gate::onAccept(Gatekeeper::Ptr p, const bs::error_code& err)
{
	verb3::net << "Acception handler invoked with error " << err.message() << std::endl;
	if(err != ba::error::operation_aborted)
	{
		gatekeepers_.Attach(p);
		//logger::bas << "Accepting incomming connection. Total gatekeepers: " << gatekeepers_.Count() << std::endl;
		p->Start();
		startAccept();
	}
}

