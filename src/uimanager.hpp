/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#ifndef UIMANAGER_HPP
#define UIMANAGER_HPP

#include <string>
#include "types.hpp"
#include "uicommons.hpp"

class UIPort;

namespace UI
{
	class Command;
	class Template;
}

class UIManager
{
	public:
	UIManager(UIPort& uiport, const std::string& templateRoot);
	void Do(const UI::Command& cmd, std::string& result);

	private:
	std::string Tpl(const std::string& tpl) const;
	void DoHome(UI::Template& content);
	void DoSearch(UI::Template& content);
	void DoSearchResults(ID id, UI::Template& content);
	UIPort& uiport_;
	std::string root_;

	UI::Preferences<UI::SortOption> sortPrefs_;
};	

#endif //UIMANAGER_HPP

