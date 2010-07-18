/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010 Andrey Stroganov <savthe@gmail.com>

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

#ifndef SEARCH_KEYKEEPER_HPP
#define SEAECH_KEYKEEPER_HPP

#include "g2nodeinfo.hpp"
#include <ctime>
#include <map>
#include <list>
#include "ip.hpp"
#include "period.hpp"

namespace g2 { class Packet; }

namespace Search {

class KeyKeeper
{
public:
	typedef std::map<ip::Address, G2::HubInfo> SearchableHubs;

	KeyKeeper();
	void OnQKA(const g2::Packet& qka, ip::Endpoint endpoint, ip::protocol::Type proto);
	void OnTimer();
	void NeedMoreHubs();
	G2::HubInfo GetRandomHub();
	bool Empty() const { return srchHubs_.empty(); }
	void TryAfter(ip::Address, uint);

private:
	typedef std::list<G2::HubInfo> PendingHubs;

	void DoQuery();
	void QueryHub(G2::HubInfo);
	PendingHubs::iterator FindPendingHub(ip::Address);

	SearchableHubs srchHubs_;
	int needKeys_;
	Time::Period periodQuery_;
};

} //namspace Search

#endif //SEARCH_KEYKEEPER_HPP

