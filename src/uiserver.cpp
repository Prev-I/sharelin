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

#include <boost/bind.hpp>

#include "uiserver.hpp"
#include "webuiclient.hpp"
#include "system.hpp"
#include "settings.hpp"
#include "ui/tag.hpp"
#include "filesystem.hpp"
#include "foreach.hpp"
#include "uireactor.hpp"

using FileSystem::Exists;

namespace {

std::string FindStyle(const std::string& style, const std::string& parent)
{
	const std::string path = parent + "/" + style;
	std::set<std::string> paths;
	paths.insert(System::Home());
	paths.insert("/usr/local/share/sharelin");
	paths.insert("/usr/share/sharelin");
#ifdef DEFAULT_ROOT
	paths.insert(std::string(DEFAULT_ROOT) + "/share/sharelin");
#endif

	std::string root;

	for(std::set<std::string>::iterator i = paths.begin(); i != paths.end(); ++i)
	{
		const std::string s = *i + "/" + path;
		System::LogBas() << "Searching style '" << style << "' in " << s << " => ";
		if(Exists(s))
		{
			System::Log() << "Found" << std::endl;
			root = s;
			break;
		}
		else System::Log() << "Not found" << std::endl;
	}

	return root;
}

} //namespace 

namespace Ui {

Server::Server(ba::io_service& io, Reactor* pReactor):
	acceptor_(io, ba::ip::tcp::v4()),
	pReactor_(pReactor)
{
}

Server::~Server()
{
	delete pReactor_;
}

void Server::Query(const Ui::Command& q, std::string& reply)
{
	pReactor_->Query(q, reply);
}

void Server::SetOption(const std::string& opt, const std::string& value)
{
	options_[opt] = value;
}

std::pair<std::string, bool> Server::GetOption(const std::string& opt) const
{
	std::pair<std::string, bool> result("0", false);
	const OptionsContainer::const_iterator i = options_.find(opt);

	if(i != options_.end())
	{
		result.first = i->second;
		result.second = true;
	}

	return result;
}

void Server::Start(uint port)
{
	ba::socket_base::reuse_address reuse(true);
	acceptor_.set_option(reuse);
	acceptor_.bind(ba::ip::tcp::endpoint(ba::ip::tcp::v4(), port));
	acceptor_.listen();
	ClientPtr pNewClient(CreateClient());
	acceptor_.async_accept(pNewClient->Socket(), boost::bind(&Server::Accept, this, pNewClient, ba::placeholders::error));
}

void Server::Detach(ClientPtr p)
{
	clients_.erase(p);
}

void Server::Accept(ClientPtr p, const bs::error_code& err)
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
		ClientPtr pNewClient(CreateClient());
		acceptor_.async_accept(pNewClient->Socket(), boost::bind(&Server::Accept, this, pNewClient, ba::placeholders::error));
	}
}

/*
void Server::UpdateSortOption(Tags::Type key, Tags::Type sortby)
{
	sortOptions_[key].Update(sortby);
}

SortOption GetSortOption(Tags::Type key) const
{
	SortOptionContainer::const_iterator i = sortOptions_.find(key);
	if(i != sortOptions_.end()) return i->second;
	return SortOption();
}
*/

void Server::Style(const std::string& style)
{
	if(style == style_) return;
	style_ = style;
	styleRoot_ = FindStyle(style, StylePrefix());
	pReactor_->Root(styleRoot_);
}

std::string Server::StyleRoot() const
{
	return styleRoot_;
}

} //namespace Ui

