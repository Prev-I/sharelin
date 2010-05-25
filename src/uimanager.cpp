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
#include <iostream>
#include "media.hpp"
#include "g2search.hpp"
#include "g2searcher.hpp"
#include "settings.hpp"
#include "application.hpp"
#include "g2net.hpp"
#include "downloadmanager.hpp"
#include "download.hpp"

//const uint64 INFINITY = 0xFFFFFFFFFFFFLL;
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

void UIManager::Do(const UI::Command& cmd, std::string& result)
{
	if(cmd.HasValue(UI::Tag::sort) && cmd.HasValue(UI::Tag::sortby))
 	{
		const UI::Tag::Type keySort = StaticName::FromString(cmd.Get(UI::Tag::sort));
		const UI::Tag::Type keySortby = StaticName::FromString(cmd.Get(UI::Tag::sortby));

		Settings::SortOption sopt = app_.pSettings->webui.sortOptions[keySort];
		if(sopt.sortby == keySortby)
			sopt.forward = !sopt.forward;
		sopt.sortby = keySortby;
		app_.pSettings->webui.sortOptions[keySort] = sopt;
	}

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
			page.Load(Tpl("status"));
			OnDL(cmd, content);
			break;
		}
	}
			
	page.Put("content", content);
	page.Format(result);
}

void UIManager::OnDL(const UI::Command& cmd, UI::Template& content)
{
	if(cmd.HasValue(UI::Tag::srch) && cmd.HasValue(UI::Tag::id))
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
	Settings::SortOption sopt = app_.pSettings->webui.sortOptions[UI::Tag::sres];
	UI::CreateOrderedSRGroups(results.begin(), results.end(), groups, sopt.sortby, sopt.forward);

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
