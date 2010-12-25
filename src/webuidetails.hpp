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

#ifndef WEBUIDETAILS_HPP
#define WEBUIDETAILS_HPP

#include <string>

#include "ui/tag.hpp"
#include "ui/sortoption.hpp"
#include "ui/template.hpp"

namespace Ui {
	class Command;
} //namespace Ui

struct WebuiDetails
{
	/*
	static void Init(const Ui::Command&, Ui::Template&);
	static void UpdateOptions(const Ui::Command&);
	static bool ExpandDownloads();
	static void SetOptions(Ui::Tags::Type, Ui::Template&);
	static unsigned int LinesPerPage();
	static Ui::SortOption GetSortOption(Ui::Tags::Type);
	static Ui::Template LoadTemplate(const std::string&);
	*/
	static std::string StylePrefix();
};

#endif //WEBUIDETAILS_HPP

