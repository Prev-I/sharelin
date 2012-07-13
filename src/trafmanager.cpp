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

#include "trafmanager.hpp"
#include "traf_client.hpp"
#include "foreach.hpp"

TrafManager::TrafManager(std::size_t max_quota):
	max_quota_(max_quota),
	timestamp_(0)
{
}

TrafManager::~TrafManager()
{
	foreach(TrafClient* c, clients_)
		c->manager_ = 0;
}

void TrafManager::attach(TrafClient* c)
{
	clients_.insert(c);
	++moment_connections_.second;
}

void TrafManager::detach(TrafClient* c)
{
	clients_.erase(c);
}


void TrafManager::tick(std::time_t now)
{
	if(timestamp_ == now) return;
	timestamp_ = now;

	if(moment_connections_.first != now)
	{
		moment_connections_.first = now;
		moment_connections_.second = 0;
	}

	const std::size_t minimal_reserved = 32;

	std::size_t quota = max_quota_;

	foreach(TrafClient* c, clients_)
	{
		meter_.add(c->used_);

		std::size_t reserved = 0;

		if(quota)
		{
			const double mult = c->used_ == c->reserved_ ? 1.5 : 1.1;
			reserved = c->used_ * mult;
		}

		reserved = std::min(reserved, quota);
		reserved = std::max(reserved, minimal_reserved);
		quota -= std::min(quota, reserved); 

		c->used_ = 0;
		c->reserved_ = reserved;
		c->throttle_ = quota == 0;
	}

	if(quota)
	{
		const std::size_t q = quota / clients_.size();
		foreach(TrafClient* c, clients_)
			c->reserved_ += q;
	}

	meter_.update();
}

