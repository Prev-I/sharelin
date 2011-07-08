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

#include <iostream>

#include <url.hpp>
#include "webuireactor.hpp"
#include "ui/query.hpp"
#include "system.hpp"
#include "settings.hpp"
#include "webuiserver.hpp"
#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include "downloadmanager.hpp"
#include "download.hpp"

using boost::istarts_with;
using boost::lexical_cast;
using boost::iequals;

void WebuiReactor::ProcessQuery()
{
	using namespace Ui;

	const std::string strQuery = StaticName::ToString(CurrentQuery().GetType());
	const std::string strReload = "webui_" + strQuery + "_reload";
	const std::string strExpandDownloads = "webui_expand_downloads";

//	for(Ui::Command::Iterator i = CurrentQuery().Begin(); i != CurrentQuery().End(); ++i)
//		std::cout << i->first << " : " << i->second << std::endl;
	switch(CurrentQuery().GetType())
	{
		case Tags::home:
		case Tags::g2stats:
		{
			SelectTemplate("home");
			QStatus();
			QNeighbors();
			QVersion();
			QG2Stats();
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
			break;
		}
		case Tags::srdel:
		{
			SelectTemplate("searches");
			QRemoveSearch();
			QSearches();
			break;
		}
		case Tags::srresume:
		{
			SelectTemplate("searches");
			QResumeSearch();
			QSearches();
			break;
		}
		case Tags::dlstop:
		{
			SelectTemplate("downloads");
			QStopDownload();
			QDownloads();
			QDownloadsHistory();
			break;
		}
		case Tags::dlresume:
		{
			SelectTemplate("downloads");
			QResumeDownload();
			QDownloads();
			QDownloadsHistory();
			break;
		}
		case Tags::dldel:
		{
			SelectTemplate("downloads");
			QRemoveDownload();
			QDownloads();
			QDownloadsHistory();
			break;
		}
		case Tags::dlpri:
		{
			SelectTemplate("downloads");
			QDownloadPriority();
			QDownloads();
			QDownloadsHistory();
			break;
		}
		case Tags::ups:
		{
			SelectTemplate("uploads");
			QUploads();
			QUploadsHistory();
			break;
		}
		case Tags::dls:
		{
			SelectTemplate("downloads");
			if(CurrentQuery().Has(Tags::expand))
				SetOption(strExpandDownloads, CurrentQuery().Get<uint>(Tags::expand));
			QDownloads();
			QDownloadsHistory();
			break;
		}
		case Tags::dlgroup:
		{
			SelectTemplate("downloads");
			QGroupAction();
			QDownloads();
			QDownloadsHistory();
			break;
		}
		case Tags::unlink:
		{
			SelectTemplate("incoming");
			QUnlink();
			QIncoming();
			break;
		}
		case Tags::uiset:
		{
			SelectTemplate("uiset");
			QUiset();
			break;
		}

		default: DefaultReactor::ProcessQuery();
	};
	
	Put("query", StaticName::ToString(CurrentQuery().GetType()));
	Put(strExpandDownloads, GetOption(strExpandDownloads).first);
}

void WebuiReactor::QUiset()
{
	for(Ui::Query::Iterator i = CurrentQuery().Begin(); i != CurrentQuery().End(); ++i)
	{
		if(!iequals(i->first, "redirect")) 
			SetOption(i->first, i->second);
	}

	const std::string& redirect = Url::Decode(CurrentQuery().Get<std::string>(Ui::Tags::redirect));
	Put("redirect", redirect);
}

uint WebuiReactor::PageSize() const
{
	const uint n = System::GetSettings()->webui.pageSize;
	return n ? n : 500;
}

void WebuiReactor::QGroupAction() const
{
	const std::string q = CurrentQuery().Get<std::string>(Ui::Tags::selected);

	for(Ui::Query::Iterator i = CurrentQuery().Begin(); i != CurrentQuery().End(); ++i)
	{
		if(!istarts_with(i->first, "id")) continue;

		try
		{
			const ID id = lexical_cast<ID>(i->first.substr(2));
			DownloadPtr pdl = System::GetDownloadMgr()->Get(id);

			if(iequals(q, "pause")) pdl->Pause();
			else if(iequals(q, "resume")) pdl->Resume();
			else if(iequals(q, "remove")) pdl->Cancel();
			else if(iequals(q, "priorityl")) pdl->Priority(0);
			else if(iequals(q, "priorityb")) pdl->Priority(1);
			else if(iequals(q, "priorityn")) pdl->Priority(2);
			else if(iequals(q, "prioritya")) pdl->Priority(3);
			else if(iequals(q, "priorityh")) pdl->Priority(4);
			System::GetDownloadMgr()->Update();
		}
		catch(std::exception& e) 
		{ 
			System::LogAdv() << "Got exception in download group operation: " << e.what() << std::endl;
		}

	}
	
}

