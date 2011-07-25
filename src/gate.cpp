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
#include "log.hpp"
#include "gatekeeper_impl.hpp"
#include "downloadmanager.hpp"
#include "uploadmanager.hpp"

Gate::Gate():
	acceptor_(app::io(), ba::ip::tcp::v4())
{
}

Gate::~Gate()
{
	shutdown();
}

ba::io_service& Gate::io()
{
	return app::io();
}

Guid Gate::guid() const
{
	return app::guid();
}

void Gate::start()
{
	const uint port = app::GetSettings()->net.listenPort;

	logger::bas << "Starting connection acceptor on port " << port << std::endl;

	ba::socket_base::reuse_address reuse(true);

	acceptor_.set_option(reuse);
	acceptor_.bind(ba::ip::tcp::endpoint(ba::ip::tcp::v4(), port));
	acceptor_.listen();

	startAccept();

	logger::bas << "Accepting connections on port: " << port << std::endl;
}

void Gate::onGiv(Gatekeeper::Ptr p)
{
	logger::adv << "Got GIV request from " << p->GetEndpoint() << std::endl;
	try
	{
		app::GetDownloadMgr()->onGiv(p->ReleaseSocket(), p->GetEndpoint(), p->Message());
		logger::adv << "Accepted GIV request from " << p->GetEndpoint() << std::endl;
	}
	catch(std::exception& e)
	{
		logger::adv << "Couldn't accept GIV request from " << p->GetEndpoint() << " => " << e.what() << std::endl;
	}
}

void Gate::onGet(Gatekeeper::Ptr p)
{
	logger::adv << "Got GET request from " << p->GetEndpoint() << std::endl;
	try
	{
		app::GetUploadMgr()->onGet(p->ReleaseSocket(), p->GetEndpoint(), p->Message());
	}
	catch(std::exception& e)
	{
		logger::adv << "Couldn't accept GET request from " << p->GetEndpoint() << " => " << e.what() << std::endl;
	}
}

void Gate::push(ip::Endpoint e)
{
	Gatekeeper::Ptr p(new GatekeeperImpl(this));
	gatekeepers_.Attach(p);
	p->Push(e);
}

void Gate::detach(Gatekeeper::Ptr p)
{
	gatekeepers_.Detach(p);
}

void Gate::startAccept()
{
	Gatekeeper::Ptr pGatekeeper(new GatekeeperImpl(this));
	acceptor_.async_accept(pGatekeeper->Socket(), boost::bind(&Gate::onAccept, this, pGatekeeper, ba::placeholders::error));
}

void Gate::shutdown()
{
	gatekeepers_.CloseAll();
}

void Gate::onAccept(Gatekeeper::Ptr p, const bs::error_code& error)
{
	gatekeepers_.Attach(p);
	logger::bas << "Accepting incomming connection. Total gatekeepers: " << gatekeepers_.Count() << std::endl;
	p->Start();
	startAccept();
}

