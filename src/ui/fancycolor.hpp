/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009 Andrey Stroganov <wieldar@gmail.com>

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

#ifndef FANCYCOLOR_HPP
#define FANCYCOLOR_HPP

#include <string>

namespace UI
{
	class FancyColor 
	{
		public:
		FancyColor(): flag(true) {} 
		FancyColor(const std::string& c1, const std::string& c2) { Reset(c1, c2); }
		void Reset(const std::string& c1, const std::string& c2);
		void Reset() { flag = true; }
		std::string Get();

		private:
		bool flag;
		std::string color1;
		std::string color2;
	};
}

#endif //FANCYCOLOR_HPP


