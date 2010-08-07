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

#ifndef UISERVER_HPP
#define UISERVER_HPP

#include <set>
#include <string>

#include <boost/shared_ptr.hpp>
#include <boost/bind.hpp>

#include "io.hpp"
#include "ui/prefs.hpp"
#include "env.hpp"

namespace UiServerInternals
{
	std::string FindStyle(const std::string&, const std::string&);
}

template <typename Client>
class UiServer
{
	typedef boost::shared_ptr<Client> ClientPtr;
public:
	UiServer(ba::io_service& io):
		acceptor_(io, ba::ip::tcp::v4())
	{
	//	prefs_.sorting.Update(Ui::Tags::sres, Ui::Tags::sources);
	}

	void Start(uint port)
	{
		ba::socket_base::reuse_address reuse(true);
		acceptor_.set_option(reuse);
		acceptor_.bind(ba::ip::tcp::endpoint(ba::ip::tcp::v4(), port));
		acceptor_.listen();
		ClientPtr pNewClient(new Client);
		acceptor_.async_accept(pNewClient->Socket(), boost::bind(&UiServer::Accept, this, pNewClient, ba::placeholders::error));
	}

	void SetStyle(const std::string& style, const std::string& prefix)
	{
		const std::string newRoot = UiServerInternals::FindStyle(style, prefix);
		if(!newRoot.empty()) styleRoot_ = newRoot;
	}

	void Detach(ClientPtr p)
	{
		clients_.erase(p);
	}

	Ui::Prefs& GetPrefs()
	{
		return prefs_;
	}

	std::string GetStyleRoot() const
	{
		return styleRoot_;
	}


private:
	void Accept(ClientPtr p, const bs::error_code& err)
	{
		if(!err)
		{
			/*
			Ip::Address addr = p->GetEndpoint().address;

			bool found = false;
			foreach(IpSegment s, System::GetSettings()->general.uisegments)
				found |= s.Contains(addr);

			if(found)
			{
				clients_.insert(p);
				p->Start();
			}
			else
			{
				System::LogBas() << "Dropping webui client connection " << addr << " (Ip not allowed)" << std::endl;
			}
			*/

			clients_.insert(p);
			p->Start();
			ClientPtr pNewClient(new Client);
			acceptor_.async_accept(pNewClient->Socket(), boost::bind(&UiServer::Accept, this, pNewClient, ba::placeholders::error));
		}
	}

	std::set<ClientPtr> clients_;
	ba::ip::tcp::acceptor acceptor_;
	Ui::Prefs prefs_;
	std::string styleRoot_;
};

#endif //UISERVER_HPP

