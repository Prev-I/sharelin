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

#include "webuidetails.hpp"
#include "ui/command.hpp"
#include "staticname.hpp"
#include "ui/tag.hpp"
#include "system.hpp"
#include "webuiserver.hpp"
#include "settings.hpp"
#include "ui/template.hpp"

//void WebuiDetails::Init(const Ui::Command& cmd, Ui::Template& tpl)
//{
	/*
	const std::string name = StaticName::ToString(cmd.Cmd());
	const std::string path = System::GetWebui()->GetStyleRoot() + "/" + name + ".tpl";
	tpl.Load(path);

	UpdateOptions(cmd);
	SetOptions(cmd.Cmd(), tpl);
	*/
//}

/*
void WebuiDetails::UpdateOptions(const Ui::Command& cmd)
{
	if(cmd.Has(Ui::Tags::sort) && cmd.Has(Ui::Tags::sortby))
	{
		const uint64 id = StaticName::FromString(cmd.Get<std::string>(Ui::Tags::sort));
		const uint64 sortby = StaticName::FromString(cmd.Get<std::string>(Ui::Tags::sortby));
		System::GetWebui()->UpdateSortOption(id, sortby);
	}

	if(cmd.Has(Ui::Tags::pgreload))
		System::GetWebui()->SetReloadRate(cmd.Cmd(), cmd.Get<uint>(Ui::Tags::pgreload));

	if(cmd.Cmd() == Ui::Tags::dl && cmd.Has(Ui::Tags::expand))
		System::GetWebui()->ExpandDownloads(cmd.Get<std::string>(Ui::Tags::expand) == "yes");
}

bool WebuiDetails::ExpandDownloads()
{
	return System::GetWebui()->ExpandDownloads();
}

void WebuiDetails::SetOptions(Ui::Tags::Type page, Ui::Template& tpl)
{
	const uint reload = System::GetWebui()->GetReloadRate(page);
	if(reload) tpl.Put("reload", reload);
}

unsigned int WebuiDetails::LinesPerPage()
{
	const int n = System::GetSettings()->webui.pageLines;
	return n > 10 ? n : 100;
}

Ui::SortOption WebuiDetails::GetSortOption(Ui::Tags::Type t)
{
	return System::GetWebui()->GetSortOption(t);
}

Ui::Template WebuiDetails::LoadTemplate(const std::string& name)
{
//	Ui::Template tpl;
//	tpl.Load(System::GetWebui()->GetStyleRoot() + "/" + name);
//	return tpl;
}
*/

std::string WebuiDetails::StylePrefix()
{
	return "webui";
}

