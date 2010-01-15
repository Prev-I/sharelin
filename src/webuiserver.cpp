/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov <wieldar@gmail.com>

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

#include "webuiserver.hpp"
#include "webuiclient.hpp"
#include "g2net.hpp"
#include "uiport.hpp"

WebUIServer::WebUIServer(ba::io_service& io, const ba::ip::tcp::endpoint& endpoint, UIPort& uiport):
	io_(io),
	acceptor_(io, endpoint),
	uiport_(uiport)
{
	WebUIClientPtr pNewClient(new WebUIClient(io_, *this, uiport_));
	acceptor_.async_accept(pNewClient->Socket(), boost::bind(&WebUIServer::Accept, this, pNewClient, ba::placeholders::error));
}

void WebUIServer::Detach(WebUIClientPtr p)
{
	clients_.erase(p);
}

void WebUIServer::Accept(WebUIClientPtr p, const bs::error_code& err)
{
	clients_.insert(p);
	p->Start();
	WebUIClientPtr pNewClient(new WebUIClient(io_, *this, uiport_));
	acceptor_.async_accept(pNewClient->Socket(), boost::bind(&WebUIServer::Accept, this, pNewClient, ba::placeholders::error));
}


