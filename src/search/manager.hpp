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

#ifndef SEARCH_MANAGER_HPP
#define SEARCH_MANAGER_HPP

#include <stdexcept>
#include <memory>
#include <map>
#include <vector>

#include <boost/shared_ptr.hpp>

#include "ip.hpp"
#include "period.hpp"
#include "../g2packet.hpp"
#include "../g2nodeinfo.hpp"
#include "defs.hpp"
#include "container.hpp"

namespace srch {

class Neighbors;
class KeyManager;
class Search;

class Manager
{
public:
	struct Error: public std::runtime_error
	{
		Error(const std::string& err): std::runtime_error(err) {}
	};

	Manager();
	~Manager();

	Searcher create(const Criteria& criteria, Initiator);
	void detach(Searcher s); 
	void tick();
	void hubConnected(ip::Address);
	void hubDisconnected(ip::Address);

	Searcher get(Guid guid) const;
	Searcher get(Id id) const;

	void onPacketQKA(const G2::Packet& qka, ip::Endpoint endpoint, ip::protocol::Type proto);
	void onPacketQH2(const G2::Packet& qh2, ip::Endpoint endpoint, ip::protocol::Type proto);
	void onPacketQA(const G2::Packet& qa, ip::Endpoint endpoint, ip::protocol::Type proto);
	void HubConnected(ip::Endpoint);
	void HubDisconnected(ip::Endpoint);

	void dump(Container&) const;

private:
	std::auto_ptr <Neighbors> neighbors_;
	std::auto_ptr <KeyManager> keyManager_;
	std::auto_ptr <Search> search_;
};

} //namespace srch

#endif //SEARCH_MANAGER_HPP

