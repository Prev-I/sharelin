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

#ifndef UPDATESWATCH_HPP
#define UPDATESWATCH_HPP

#include "io.hpp"
#include "httpant.hpp"
#include "period.hpp"

class UpdatesWatch
{
public:
	UpdatesWatch(ba::io_service&);
	void OnTimer();
	void Shutdown();

	uint Birthday() const { return birthday_; }
	std::string Tag() const { return tag_; }
	std::string Link() const { return link_; }
	std::string Text() const { return text_; }
	bool NewVersion() const;
private:
	boost::shared_ptr<HttpAnt> pAnt_;
	void OnFinished(const HttpAnt::Error&);
	Time::Period periodFetch_;

	uint birthday_;
	std::string tag_;
	std::string link_;
	std::string text_;
	
};

#endif //UPDATESWATCH_HPP

