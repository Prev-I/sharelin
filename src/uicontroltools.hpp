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

#ifndef UICONTROLTOOLS_HPP
#define UICONTROLTOOLS_HPP

#include "searcher.hpp"

namespace UiControlTools {

typedef boost::shared_ptr<Search::Searcher> SearcherPtr;

std::string NameFromCriteria(const Search::Criteria& criteria)
{
	std::string dn = criteria.dn;
	if(!criteria.sha1.Empty())
		dn = "SHA1 hash: " + criteria.sha1.ToString();
	else if(!criteria.ttr.Empty())
		dn = "TTR hash: " + criteria.ttr.ToString();
	else if(!criteria.ed2k.Empty())
		dn = "ED2K hash: " + criteria.ed2k.ToString();
	else if(!criteria.md5.Empty())
		dn = "MD5 hash: " + criteria.md5.ToString();
	return dn;
}
	
struct ShareWriter
{
	ShareWriter(Ui::Template& tpl): tpl_(tpl) {}

	void operator()(Share::ManagedInfo inf)
	{
		tpl_.Put("name", inf.Name());
		tpl_.Put("path", inf.Path());
		tpl_.Put("size", Ui::HumanReadable(inf.Size()));
		tpl_.Put("type", Ui::FileType(inf.Name()));
		tpl_.Put("hits", inf.Hits());
		tpl_.Put("requests", inf.Requests());
	}
	Ui::Template& tpl_;
};

struct SearchResultWriter
{
	SearchResultWriter(Ui::Template& tpl, const std::string& grpTemplate, ID sid): tpl_(tpl), sid_(sid) 
	{
		tplGroup_.Load(grpTemplate);
	}

	void operator()(const Ui::SearchResultGroup& g)
	{
 		tplGroup_.ClearValues();
		size_t showNames = 2;
		std::string fileType;
 		for(Ui::SearchResultGroup::RankedNames::const_iterator iName = g.names.begin(); iName != g.names.end() && showNames; ++iName, --showNames)
 		{
 			tplGroup_.Put("name", Ui::AdaptString(iName->first));
 			tplGroup_.Put("rid", iName->second);
 			tplGroup_.Put("sid", sid_);
 			if(fileType.empty())
				fileType = Ui::FileType(iName->first);
 
 		}
 
 		tpl_.Put("name", tplGroup_);
 		tpl_.Put("size", Ui::HumanReadable(g.fileSize));
 		tpl_.Put("type", fileType);
		tpl_.Put("sources", g.sources);
	}

	Ui::Template& tpl_;
	Ui::Template tplGroup_;
	ID sid_;
};

template <typename Iter, typename Output> void PagedOutput(uint page, Iter begin, Iter end, Output out)
{
	const uint perPage = System::GetSettings()->webui.pageLines;
	const uint lower = page * perPage;
	const uint upper = (page + 1) * perPage - 1;
	uint count = 0;
	for(Iter i = begin; i != end; ++i, ++count)
		if(count >= lower && count < upper) out(*i);
}

template <typename T> void MakePageIterators(uint page, T& begin, T& end)
{
}

uint CountPages(uint elements, uint perPage)
{
	return elements % perPage ? elements / perPage + 1 : elements / perPage;
}

} //namespace UiControlTools

#endif //UICONTROLTOOLS_HPP

