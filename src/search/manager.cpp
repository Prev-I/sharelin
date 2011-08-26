/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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

#include <assert.h>

#include "manager.hpp"
#include "privatesearcher.hpp"
#include "search.hpp"
#include "keykeeper.hpp"
#include "keygather.hpp"

namespace srch {

Manager& Manager::instance()
{
	static Manager obj;
	return obj;
}

Manager::Manager():
	pKeeper_	(new KeyKeeper),
	pGather_	(new KeyGather(pKeeper_.get())),
	pSearch_	(new Search(pKeeper_.get(), pGather_.get()))
{
}

Manager::~Manager()
{
}

void Manager::onPacketQA(const G2::Packet& pk, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	pSearch_->onQA(pk, endpoint, proto);
}

void Manager::detach(Searcher s) 
{ 
	pSearch_->remove(s);
}

Searcher Manager::get(Guid guid) const 
{ 
	return pSearch_->get(guid);
}

Searcher Manager::get(Id id) const 
{ 
	return pSearch_->get(id); 
}

void Manager::dump(Container& c) const
{
	pSearch_->dump(c);
}

void Manager::debug() const
{
	pKeeper_->debug();
	pGather_->debug();
	pSearch_->debug();
}

void Manager::onPacketQH2(const G2::Packet& qh2, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	pSearch_->onQH2(qh2, endpoint);
}

void Manager::onPacketQKA(const G2::Packet& qka, ip::Endpoint endpoint, ip::protocol::Type proto)
{
	pGather_->onQKA(qka, endpoint, proto);
}

void Manager::tick()
{
	pSearch_->tick();
	pGather_->tick();
	pKeeper_->tick();
}

Searcher Manager::create(const Criteria& c, Initiator t)
{
	return pSearch_->create(c, t);
}

} //namespace srch

