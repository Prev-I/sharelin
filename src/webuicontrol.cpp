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

#include "uimanager.hpp"
#include "ui/command.hpp"
#include "ui/template.hpp"
#include "uicommons.hpp"
#include <identity.hpp>
#include "g2node.hpp"
#include <boost/shared_ptr.hpp>
#include <boost/lexical_cast.hpp>
#include <iostream>
#include "media.hpp"
#include "g2search.hpp"
#include "g2searcher.hpp"
#include "settings.hpp"
#include "application.hpp"
#include "g2net.hpp"
#include "downloadmanager.hpp"
#include "download.hpp"
#include "ui/sortprefs.hpp"

using boost::lexical_cast;

typedef boost::shared_ptr<G2Searcher> SearcherPtr;

UIManager::UIManager(Application& app, const std::string& templateRoot):
	app_(app),
	root_(templateRoot)
{
}

void UIManager::OnSRCH(const UI::Command& cmd, UI::Template& content)
{
	if(cmd.HasValue(UI::Tag::dn))
	{
		SearchCriteria criteria;

		criteria.dn = cmd.Get(UI::Tag::dn);
		if(cmd.HasValue(UI::Tag::min))
			criteria.min = cmd.Get<uint64>(UI::Tag::min);
		if(cmd.HasValue(UI::Tag::max))
			criteria.max = cmd.Get<uint64>(UI::Tag::max);
		if(cmd.HasValue(UI::Tag::media))
			criteria.mediaType = Media::FromString(cmd.Get(UI::Tag::media));
		if(cmd.HasValue(UI::Tag::ext))
		{
			std::stringstream s(cmd.Get(UI::Tag::ext));
			std::string ext;
			while(s >> ext)
				criteria.extensions.insert(ext);
		}
		app_.pSearch->Create(criteria);
	}
	else if(cmd.HasValue(UI::Tag::show))
	{
		DoSearchResults(cmd.Get<ID>(UI::Tag::show), content);
	}
	else if(cmd.HasValue(UI::Tag::stop))
	{
		try
		{
			SearcherPtr p = app_.pSearch->Get(cmd.Get<ID>(UI::Tag::stop));
			p->SetRate(0);
		}
		catch(G2Search::Error&)
		{
		}
	}
	DoSearch(content);
}

void UIManager::UpdateSort(const UI::Command& cmd)
{
	if(cmd.HasValue(UI::Tag::sort) && cmd.HasValue(UI::Tag::sortby))
	{
		const uint64 id = cmd.Get<uint64>(UI::Tag::sort);
		const uint64 sortby = cmd.Get<uint64>(UI::Tag::sortby);
		app_.pSettings->webui.sortPrefs.Update(id, sortby);

	}
}

void UIManager::DoCommand(const UI::Command& cmd, std::string& result)
{
	UpdateSort(cmd);

	UI::Template content;
	UI::Template page;
	switch(cmd.Cmd())
	{
		case UI::Tag::kill:
		{
			app_.Shutdown();
			return;
		}

		case UI::Tag::home: 
		{
			page.Load(Tpl("page"));
			DoHome(content);
			page.Put("pgname", "home");
			break;
		}
		case UI::Tag::srch: 
		{	
			page.Load(Tpl("page"));
			OnSRCH(cmd, content); 
			page.Put("pgname", "search");
			break;
		}
		case UI::Tag::dl:
		{
			if(cmd.HasValue(UI::Tag::srch) && cmd.HasValue(UI::Tag::id))
			{
				page.Load(Tpl("status"));
				CreateDownload(cmd, content);
			}
			else if(cmd.HasValue(UI::Tag::info))
			{
				page.Load(Tpl("page"));
				ShowDownload(cmd, content);
			}
			else 
			{
				if(cmd.HasValue(UI::Tag::del))
				{
					app_.pDownloadMan->Get(cmd.Get<ID>(UI::Tag::del))->Cancel();
					app_.pDownloadMan->Update();
				}

				page.Load(Tpl("page"));
				page.Put("pgname", "downloads");
				ShowDownloads(cmd, content);
			}
			break;
		}
	}
			
	page.Put("content", content);
	page.Format(result);
}

void UIManager::Do(const UI::Command& cmd, std::string& result)
{
	try { DoCommand(cmd, result); }
	catch(std::exception& e)
	{
		result.clear();
		UI::Template page(Tpl("status"));
		page.Put("content", "Error occured: " + std::string(e.what()));
		page.Format(result);
	}

}

void UIManager::ShowDownloads(const UI::Command& cmd, UI::Template& content)
{
	content.Load(Tpl("downloads"));
	//Template tpl_dlr("downloaders.tpl");

	std::vector<DownloadPtr> dls;
	app_.pDownloadMan->Dump(std::back_inserter(dls));

	app_.pSettings->webui.expandDownloads = false;
	content.Put("expanded_download", app_.pSettings->webui.expandDownloads);

	content.Put("total_downloads", dls.size());
	for(uint i = 0; i < dls.size(); ++i)
	{
		DownloadPtr p = dls[i];
		SFInfoPtr pinf = p->GetFileInfo();
		content.Put("expanded_download", app_.pSettings->webui.expandDownloads);

		content.Put("download_name", UI::AdaptString(pinf->name));
		content.Put("download_size", UI::HumanReadable(pinf->size));
		content.Put("download_rate", lexical_cast<std::string>(p->AvrRate() / 1024));
		content.Put("sources", p->CountSources());
		content.Put("active_sources", p->CountDownloaders());
		content.Put("progress", "n/a");
		content.Put("download_id", pinf->partial);
		content.Put("priority", int(p->Priority()));
		content.Put("dl_paused", p->Status() == Download::PAUSED);

		content.Put("downloaders", "");
		switch(p->Status())
		{
			case Download::TRANSFER: content.Put("status", "transfer"); break; 
			case Download::HASH: content.Put("status", "hash"); break; 
			case Download::MOVE: content.Put("status", "move"); break; 
			case Download::DONE: content.Put("status", "done"); break; 
			case Download::PAUSED: content.Put("status", "paused"); break; 
			case Download::QUEUED: content.Put("status", "queued"); break; 
			case Download::STOPPED: content.Put("status", "stopped"); break; 
			case Download::ERROR: content.Put("status", "error"); break; 
			case Download::CANCELED: content.Put("status", "canceled"); break; 
			default: assert(!"can't be here");
		}
		
	}


	//Settings::SortOption sopt = app_.pSettings->webui.sortOptions[UI::Tag::dl];
	//UI::CreateOrderedSRGroups(results.begin(), results.end(), groups, sopt.sortby, sopt.forward);
	/*
	
	for(uint i = 0; i < ids.size(); i++) 
	{
		DownloadInfo inf;
		if(!download_manager.GetDownloadInfo(ids[i], inf))
			continue;
		
		tpl.Add("download_name", AdaptString(inf.file_name));
		tpl.Add("download_size", ui::HumanReadable(inf.file_size));
		tpl.Add("download_rate", ToString(inf.avr_in/1024) + "kbps");
		tpl.Add("sources", inf.total_sources);
		tpl.Add("active_sources", inf.downloaders.size());
		tpl.Add("progress", inf.status == Download::MOVE ? "Moving" : ToString(ui::Progress(inf.file_map->BytesInParts(FP_FULL | FP_VALID), inf.file_size)));
		tpl.Add("download_id", ids[i]);
		tpl.Add("priority", int(inf.priority));
		tpl.Add("dl_paused", inf.status == Download::PAUSED);
		tpl.Add("expanded_download", prefGeneral.Get(wui::showDownloaders));
		switch(inf.status)
		{
			case Download::TRANSFER: tpl.Add("status", "transfer"); break;
			case Download::HASH: tpl.Add("status", "hash"); break;
			case Download::MOVE: tpl.Add("status", "move"); break;
			case Download::DONE: tpl.Add("status", "done"); break;
			case Download::PAUSED: tpl.Add("status", "paused"); break;
			case Download::QUEUED: tpl.Add("status", "queued"); break;
			case Download::STOPPED: tpl.Add("status", "stopped"); break;
			case Download::ERROR: tpl.Add("status", "error"); break;
			case Download::CANCELED: tpl.Add("status", "canceled"); break;
		} 
		
		tpl_dlr.ClearValues();
		if(ToLower(prefGeneral.Get(wui::showDownloaders)) == "yes") {
			std::vector<DownloaderInfo>::iterator idlr;
			for(idlr = inf.downloaders.begin(); idlr != inf.downloaders.end(); idlr++) {
				tpl_dlr.Add("address", AddrToStr(idlr->address));
				tpl_dlr.Add("pushed", idlr->pushed);
			
				switch (idlr->status) {
					case Downloader::INIT: tpl_dlr.Add("status", "init"); break;
					case Downloader::IDLE: tpl_dlr.Add("status", "idle"); break;
					case Downloader::CONNECT: tpl_dlr.Add("status", "connect"); break;
					case Downloader::TRANSFER: tpl_dlr.Add("status", idlr->task == Downloader::FILE ? "file" : "tiger"); break;
					case Downloader::REPLY: tpl_dlr.Add("status", "reply"); break;
					case Downloader::QUEUED: tpl_dlr.Add("status", "queued"); break;
					case Downloader::CLOSED: tpl_dlr.Add("status", "closed"); break;
				};
				
				tpl_dlr.Add("left", ui::RankedNumber(idlr->offset, "&nbsp;"));
				tpl_dlr.Add("right", ui::RankedNumber(idlr->offset + idlr->length - 1, "&nbsp;"));
				tpl_dlr.Add("length", ui::RankedNumber(idlr->length, "&nbsp;"));
				tpl_dlr.Add("total", ui::HumanReadable(idlr->received_total));
				tpl_dlr.Add("qnum", idlr->queue_pos);
				tpl_dlr.Add("qsize", idlr->queue_total);
				tpl_dlr.Add("rate", ui::HumanReadable(idlr->avr_in));
			}
			tpl.Add("downloaders", tpl_dlr);
		}
		else tpl.Add("downloaders", "");

	}
	
	Statistics::DownloadedFilesType recently = statisticsManager.GetStatistics().recentlyDownloaded;
	for(Statistics::DownloadedFilesType::iterator i = recently.begin(); i != recently.end(); i++) 
	{
		tpl.Add("recently_name", i->first);
		tpl.Add("recently_type", FileType(i->first));
		
		int fd = open((settings.general.complete_folder + "/" + i->first).c_str(), O_RDONLY);
		if(fd >= 0) {
			tpl.Add("recently_size", ui::HumanReadable(lseek(fd, 0, SEEK_END)));
			close(fd);
		} else tpl.Add("recently_size", "");
	}

	return tpl.Get();
	*/
}

void UIManager::CreateDownload(const UI::Command& cmd, UI::Template& content)
{
	SearcherPtr p;
	ID id;
	try
	{
		p = app_.pSearch->Get(cmd.Get<ID>(UI::Tag::srch));
	id = cmd.Get<ID>(UI::Tag::id);
	}
	catch(G2Search::Error&)
	{
		content.PutLine("Bad search");
		return;
	}

	SearchResult r;
	try { r = p->GetResult(id); }
	catch (std::runtime_error&)
	{
		content.PutLine("Bad result");
		return;
	}

	DownloadRequest req;
	req.sha1 = r.hit.sha1;
	req.ttr = r.hit.ttr;
	req.md5 = r.hit.md5;
	req.ed2k = r.hit.ed2k;
	req.size = r.hit.size;
	req.name = r.hit.dn;

	DownloadPtr pDownload;
	try { pDownload = app_.pDownloadMan->Create(req); }
	catch (DownloadCreateError& err)
	{
		content.PutLine("Can't create download. Reason: " + std::string(err.what()));
		return; 
	}
	

	std::vector<SearchResult> results;
	p->DumpResults(std::back_inserter(results));
	for(std::size_t i = 0; i < results.size(); ++i)
	{
		const QueryHit& tmp = results[i].hit;
		if(
			(!tmp.sha1.Empty() && tmp.sha1 == req.sha1) || 
			(!tmp.ttr.Empty() && tmp.ttr == req.ttr) || 
			(!tmp.md5.Empty() && tmp.md5 == req.md5) || 
			(!tmp.ed2k.Empty() && tmp.ed2k == req.ed2k)
		  )
		{
			pDownload->AddSource(results[i].source);
		}
	}
}

void UIManager::ShowDownload(const UI::Command& cmd, UI::Template& content)
{


}

void UIManager::DoHome(UI::Template& content)
{
	content.Load(Tpl("home"));
	content.Put("full_name", Ident::fullname);
	content.Put("total_downloads", "Not implemented");
	content.Put("total_uploads", "Not implemented");
	content.Put("total_searches", "Not implemented");
	content.Put("hr_avr_bw_in", "Not implemented");
	content.Put("hr_avr_bw_out", "Not implemented");

	typedef boost::shared_ptr<G2Node> G2NodePtr;
	typedef std::vector < G2NodePtr > NodesType;
	NodesType nodes;
	app_.pNet->DumpNodes(std::back_inserter(nodes));
	for(std::size_t i = 0; i < nodes.size(); ++i)
	{
		content.Put("num", i + 1);
		content.Put("address", nodes[i]->Info().endpoint.ToString());
		switch(nodes[i]->Status())
		{
			case G2Node::CONNECT: content.Put("status", "connecting"); break;
			case G2Node::G2: content.Put("status", "connected"); break;
			case G2Node::HANDSHAKE: content.Put("status", "handshaking"); break;
			case G2Node::CLOSE: content.Put("status", "disconnecting"); break;
			default: content.Put("status", "unknown"); break;

		}
	}
}

void UIManager::DoSearch(UI::Template& content)
{
	typedef std::list<SearcherPtr> SearchersType;

	SearchersType searchers;
	app_.pSearch->DumpSearchers(std::back_inserter(searchers));
	content.Load(Tpl("searches"));
	content.Put("total_searches", searchers.size());

	for(SearchersType::iterator i = searchers.begin(); i != searchers.end(); ++i)
	{
		SearcherPtr p = *i;
		SearchCriteria crit = p->GetCriteria();
		content.Put("id", p->GetID());
		std::stringstream s;
		s << crit.dn;
		if(crit.min) 
			s << ", Min: " << crit.min;
		if(crit.max && crit.max != INFINITY) 
			s << ", Max: " << crit.max;
		content.Put("criteria", s.str());
		content.Put("extensions", "not implemented");
		content.Put("hits", p->CountResults());
		content.Put("active", "1");
		content.Put("endless", "1");
	}
}

void UIManager::DoSearchResults(ID id, UI::Template& content)
{
	SearcherPtr pSearcher;
	content.Load(Tpl("results"));
	try
	{
		pSearcher = app_.pSearch->Get(id);
	}
	catch (G2Search::Error& err)
	{
		content.PutLine("Bad id");
		return;
	}

	content.PutLine("good id");

	typedef std::vector<SearchResult> ResultsContainer;
	ResultsContainer results;
	pSearcher->DumpResults(std::back_inserter(results));

	SearchCriteria criteria = pSearcher->GetCriteria();
	content.Put("endless", criteria.endless);
	content.Put("dn", criteria.dn);
	content.Put("id", id);

	if(criteria.min)
		content.Put("min", UI::HumanReadable(criteria.min));
	if(criteria.max)
		content.Put("max", UI::HumanReadable(criteria.max));
	content.Put("extensions", UI::FormatExtensions(criteria.extensions.begin(), 
				criteria.extensions.end()));

	UI::SRGroupContainer groups;
	UI::CreateOrderedSRGroups(results.begin(), results.end(), groups, app_.pSettings->webui.sortPrefs.Option(UI::Tag::sres));

	UI::Template tpl_group(Tpl("resultsgroup"));

 	for(UI::SRGroupContainer::iterator i = groups.begin(); i != groups.end(); ++i)
 	{
 		tpl_group.ClearValues();
		size_t showNames = 2;
		std::string fileType;
 		for(UI::SearchResultGroup::RankedNames::iterator iName = i->names.begin(); iName != i->names.end() && showNames; ++iName, --showNames)
 		{
 			tpl_group.Put("name", UI::AdaptString(iName->first));
 			tpl_group.Put("rid", iName->second);
 			tpl_group.Put("sid", id);
 			if(fileType.empty())
				fileType = UI::FileType(iName->first);
 
 		}
 
 		content.Put("name", tpl_group);
 		content.Put("size", UI::HumanReadable(i->fileSize));
 		content.Put("type", fileType);
		content.Put("sources", i->sources);
 	}
/*

  853 	if(!ui::GetOrderedSRGroups(id, groups, prefSort.Get(wui::searchResults)))
  854 		return "Bad search ID (something wrong)";
  855 
  856 	Template tpl_group("resultsgroup.tpl");
  857 
  858 	for(ui::SRGroupContainer::iterator i = groups.begin(); i != groups.end(); ++i)
  859 	{
    860 		tpl_group.ClearValues();
    861 		size_t showNames = 2;
    862 		std::string fileType;
    863 		for(ui::SearchResultGroup::RankedNames::iterator iName = i->names.begin(); iName != i->names.end() && showNames; ++iName, --showNames)
    864 		{
      865 			tpl_group.Add("name", AdaptString(iName->first));
      866 			tpl_group.Add("rid", iName->second);
      867 			tpl_group.Add("sid", id);
      868 			if(fileType.empty())
      869 				fileType = FileType(iName->first);
      870 
      871 		}
    872 
    873 		tpl.Add("name", tpl_group);
    874 		tpl.Add("size", ui::HumanReadable(i->fileSize));
    875 		tpl.Add("type", fileType);
    876 		tpl.Add("sources", i->sources);
    877 	}
  878 
  879 	return tpl.Get();
  */
}

std::string UIManager::Tpl(const std::string& tpl) const
{
	return root_ + "/" + tpl + ".tpl";
}
