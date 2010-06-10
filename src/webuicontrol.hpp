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

#ifndef WEBUICONTROL_HPP
#define WEBUICONTROL_HPP

#include <string>
#include "types.hpp"
#include "uicommons.hpp"
#include "ui/template.hpp"

class Application;

namespace ui
{
	class Command;
}

class WebuiControl 
{
public:
	WebuiControl(Application& app, const ui::Command& cmd, std::string& result);

private:
	void Do();
	std::string Tpl(const std::string& tpl);

	//controls
	void CntHome();
	void CntCreateSearch();
	void CntSearchResults();
	void CntShowAllDownloads();
	void CntCreateDownload();
	void CntShowSearches();
	void CntShowDownload();
	void CntCreateDownloadFromLink();
	void CntCreateDownloadFromEd2k(const std::string&);
	void CntCreateDownloadFromMagnet(const std::string&);

	void Page(const std::string&, std::string name = "");
	void Content(const std::string& cnt);

	template <typename T>
	void Put(const std::string& key, const T& val) { content_.Put(key, val); }

	Application& app_;
	const ui::Command& command_;
	ui::Template page_;
	ui::Template content_;
};	

#endif //WEBUICONTROL_HPP

