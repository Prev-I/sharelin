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

#include "webuireactor.hpp"
#include "ui/command.hpp"
#include "system.hpp"
#include "settings.hpp"
#include "webuiserver.hpp"

void WebuiReactor::ProcessQuery()
{
	using namespace Ui;

	switch(CurrentQuery()->Cmd())
	{
		case Tags::home:
		{
			SelectTemplate("home");
			QStatus();
			QNeighbors();
			QVersion();
			break;
		}
		case Tags::sr:
		{
			SelectTemplate("searches");
			QNewSearch();
			QSearches();
			break;
		}
		case Tags::srstop:
		{
			SelectTemplate("searches");
			QStopSearch();
			QSearches();
		}
		case Tags::srdel:
		{
			SelectTemplate("searches");
			QRemoveSearch();
			QSearches();
		}
		case Tags::srresume:
		{
			SelectTemplate("searches");
			QResumeSearch();
			QSearches();
		}
		case Tags::dlstop:
		{
			SelectTemplate("downloads");
			QStopDownload();
			QDownloads();
			break;
		}
		case Tags::dlresume:
		{
			SelectTemplate("downloads");
			QResumeDownload();
			QDownloads();
			break;
		}
		case Tags::dldel:
		{
			SelectTemplate("downloads");
			QRemoveDownload();
			QDownloads();
			break;
		}
		case Tags::dlpri:
		{
			SelectTemplate("downloads");
			QDownloadPriority();
			QDownloads();
			break;
		}
		case Tags::dls:
		{
			SelectTemplate("downloads");
			if(CurrentQuery()->Has(Tags::expand))
				System::GetWebui()->ExpandDownloads(CurrentQuery()->Get<uint>(Tags::expand));
			QDownloads();
			break;
		}
		default: DefaultReactor::ProcessQuery();
	};
	
	Put("webui_expand_downloads", System::GetWebui()->ExpandDownloads());
}

uint WebuiReactor::PageSize() const
{
	return System::GetSettings()->webui.pageLines;
}
