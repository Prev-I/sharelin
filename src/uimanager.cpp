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

#include "uimanager.hpp"
#include "uiport.hpp"
#include "ui/command.hpp"
#include "ui/template.hpp"
#include <identity.hpp>
#include "g2node.hpp"
#include <boost/shared_ptr.hpp>
#include <iostream>
#include "media.hpp"
#include "g2search.hpp"
#include "g2searcher.hpp"

const uint64 INFINIT = 0xFFFFFFFFFFFFLL;

UIManager::UIManager(UIPort& uiport, const std::string& templateRoot):
	uiport_(uiport), root_(templateRoot)
{
}

void UIManager::Do(const UI::Command& cmd, std::string& result)
{
	UI::Template content;
	UI::Template page(Tpl("page"));
	switch(cmd.Cmd())
	{
		case UI::Tag::home: 
		{
			DoHome(content);
			page.Put("pgname", "home");
			break;
		}
		case UI::Tag::srch:
		{
			if(cmd.HasValue(UI::Tag::dn))
			{
				boost::shared_ptr<G2Searcher> pSearcher (new G2Searcher);

				pSearcher->criteria.dn = cmd.Get(UI::Tag::dn);
				if(cmd.HasValue(UI::Tag::min))
					pSearcher->criteria.min = cmd.Get<uint64>(UI::Tag::min);
				if(cmd.HasValue(UI::Tag::max))
					pSearcher->criteria.max = cmd.Get<uint64>(UI::Tag::max);
				if(cmd.HasValue(UI::Tag::media))
					pSearcher->criteria.mediaType = Media::FromString(cmd.Get(UI::Tag::media));
				if(cmd.HasValue(UI::Tag::ext))
				{
					std::stringstream s(cmd.Get(UI::Tag::ext));
					std::string ext;
					while(s >> ext)
						pSearcher->criteria.extensions.insert(ext);
				}
				pSearcher->type = G2Searcher::USER;
				pSearcher->rate = 3;
				uiport_.g2search.Attach(pSearcher);
			}
			DoSearch(content);
			page.Put("pgname", "search");
			break;
		}
	}
			
	page.Put("content", content);
	page.Format(result);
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
	uiport_.g2net.DumpNodes(std::back_inserter(nodes));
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
	typedef boost::shared_ptr<G2Searcher> SearcherPtr;
	typedef std::list<SearcherPtr> SearchersType;
	SearchersType searchers;
	uiport_.g2search.DumpSearchers(std::back_inserter(searchers));
	content.Load(Tpl("searches"));
	content.Put("total_searches", searchers.size());

	for(SearchersType::iterator i = searchers.begin(); i != searchers.end(); ++i)
	{
		SearcherPtr p = *i;
		SearchCriteria crit = p->criteria;
		content.Put("id", p->id);
		std::stringstream s;
		s << crit.dn;
		if(crit.min) 
			s << ", Min: " << crit.min;
		if(crit.max && crit.max != INFINITY) 
			s << ", Max: " << crit.max;
		content.Put("criteria", s.str());
		content.Put("extensions", "not implemented");
		content.Put("hits", p->results.size());
		content.Put("active", "1");
		content.Put("endless", "1");
	}
}

std::string UIManager::Tpl(const std::string& tpl) const
{
	return root_ + "/" + tpl + ".tpl";
}
