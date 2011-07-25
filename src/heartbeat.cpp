/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011 Andrey Stroganov <savthe@gmail.com>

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

#include <ctime>

#include <boost/bind.hpp>

#include "app.hpp"
#include "heartbeat.hpp"

Heartbeat::Heartbeat(Application* pApplication, unsigned int delay):
	pApplication_(pApplication),
	timer_(pApplication_->io()),
	delay_(delay)
{
}
	
void Heartbeat::start()
{
	timer_.expires_from_now(boost::posix_time::milliseconds(delay_));
	timer_.async_wait(boost::bind(&Heartbeat::onTimer, this, boost::asio::placeholders::error));
}

void Heartbeat::onTimer(const bs::error_code& err)
{
	if(!err)
	{
		pApplication_->onTimer(std::time(0));
		start();
	}
}

void Heartbeat::cancel()
{
	timer_.cancel();
}

