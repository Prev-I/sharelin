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

#ifndef WEBUIREACTOR_HPP
#define WEBUIREACTOR_HPP

#include "defaultreactor.hpp"

class WebuiReactor: public DefaultReactor
{
protected:
	void ProcessQuery();
	uint PageSize() const;
	void QGroupAction() const;
	/*
	static void React(const Ui::Command& cmd, Ui::Template& tpl)
	{
		typedef WebuiDetails Details;
		typedef UiCategories<Details> Cat;

		switch(cmd.Cmd())
		{
			case Ui::Tags::home:
				Cat::PutStatus(tpl);
				Cat::PutNeighbors(tpl);
				Cat::PutUpdates(tpl);
				break;
			case Ui::Tags::sr:
				DefaultReactor<Details>::React(cmd, tpl);
				Cat::PutSearches(tpl);
				break;
			default: DefaultReactor<Details>::React(cmd, tpl);
		}
	}
	*/
};

#endif //WEBUIREACTOR_HPP
