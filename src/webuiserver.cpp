/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov <savthe@gmail.com>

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
#include "system.hpp"
#include "settings.hpp"
#include "ui/tag.hpp"

WebUIServer::WebUIServer(ba::io_service& io):
	acceptor_(io, ba::ip::tcp::v4())
{
	prefs_.sorting.Update(Ui::Tags::sres, Ui::Tags::sources);
}

Ui::Prefs& WebUIServer::GetPrefs()
{
	return prefs_;
}

void WebUIServer::Start()
{
	System::LogBas() << "Starting web ui server on port " << System::GetSettings()->webui.port << std::endl;

	ba::socket_base::reuse_address reuse(true);
	acceptor_.set_option(reuse);
	acceptor_.bind(ba::ip::tcp::endpoint(ba::ip::tcp::v4(), System::GetSettings()->webui.port));
	acceptor_.listen();
	WebUIClientPtr pNewClient(new WebUIClient);
	acceptor_.async_accept(pNewClient->Socket(), boost::bind(&WebUIServer::Accept, this, pNewClient, ba::placeholders::error));
}

void WebUIServer::Detach(WebUIClientPtr p)
{
	clients_.erase(p);
}

void WebUIServer::Accept(WebUIClientPtr p, const bs::error_code& err)
{
	if(!err)
	{
		clients_.insert(p);
		p->Start();
		WebUIClientPtr pNewClient(new WebUIClient);
		acceptor_.async_accept(pNewClient->Socket(), boost::bind(&WebUIServer::Accept, this, pNewClient, ba::placeholders::error));
	}
}


