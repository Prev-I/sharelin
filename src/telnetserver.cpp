/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#include "telnetclient.hpp"
#include "settings.hpp"
#include "io.hpp"
#include "telnetreactor.hpp"
#include "telnetserver.hpp"
#include "settings.hpp"
#include "ui_mgr.hpp"

TelnetServer::TelnetServer(UiMgr& m):
	Ui::Server(app::io(), new TelnetReactor(m))
{
}

void TelnetServer::Start()
{
	Style(app::settings().telnet.style);
	Ui::Server::Start(app::settings().telnet.port);
}

std::string TelnetServer::StylePrefix() const
{
	return "telnet";
}

Ui::Server::ClientPtr TelnetServer::CreateClient()
{
	return boost::shared_ptr<TelnetClient>(new TelnetClient(this));
}
