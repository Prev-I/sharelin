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

#include <ctime>

#include <boost/bind.hpp>

#include "searcher.hpp"
#include "ui/template.hpp"
#include "managedinfo.hpp"
#include "netfwd.hpp"
#include "ui/sortoption.hpp"

namespace Ui {

typedef boost::shared_ptr<Search::Searcher> SearcherPtr;

std::string HumanReadable(uint64 x);
std::string TimeRange(std::time_t);
std::string FileType(const std::string& name);
std::string AdaptString(std::string s);
uint Progress(uint64 n, uint64 total);
uint DownloadProgress(DownloadPtr);
uint64 GetSizeValue(const std::string& s);
std::string RankedNumber(uint64 x, const std::string& separator);
uint CountPages(uint elements, uint perPage);
std::string NameFromCriteria(const Search::Criteria& criteria);
std::string FindStyle(const std::string& style, const std::string& parent);

struct SearchResultGroup
{
	typedef std::pair<std::string, ID> NameIdPair;
	typedef std::vector<NameIdPair> RankedNames;
	uint64 fileSize;
	uint sources;
	RankedNames names;
	char alpha;
};

struct TempRankName
{
	std::string name;
	ID id;
	uint counter;
	TempRankName(): id(0), counter(0) {}
};

struct TempRankName_to_RankName
{
	SearchResultGroup::NameIdPair operator()(const TempRankName& tmp)
	{
		SearchResultGroup::NameIdPair x;
		x.first = tmp.name;
		x.second = tmp.id;
		return x;
	}
};

typedef std::vector<SearchResultGroup> SRGroupContainer;

bool operator< (const TempRankName& r1, const TempRankName& r2);

template <typename T>
std::string FormatExtensions(T begin, T end)
{
	std::stringstream s;
	for(T i = begin; i != end; ++i)
	{
		if(i != begin) s << ", ";

		s << *i;
	}

	return s.str();
}


template <typename InputIterator>
SearchResultGroup::RankedNames MakeRankedNames(InputIterator resItersBegin, InputIterator resItersEnd)
{
	std::map<std::string, TempRankName> rankTop;
	for(InputIterator i = resItersBegin; i != resItersEnd; ++i)
	{
		const Search::Result& result = **i;
		if(rankTop.find(result.hit.dn) == rankTop.end())
		{
			TempRankName tmp;
			tmp.name = result.hit.dn;
			tmp.id = result.id;
			rankTop[result.hit.dn] = tmp;
		}
		rankTop[result.hit.dn].counter++;
	}

	std::vector<TempRankName> tempRanks;
	for(std::map<std::string, TempRankName>::iterator i = rankTop.begin(); i != rankTop.end(); ++i)
		tempRanks.push_back(i->second);	

	std::sort(tempRanks.begin(), tempRanks.end());
	SearchResultGroup::RankedNames names;
	std::transform(tempRanks.begin(), tempRanks.end(), std::back_inserter(names), TempRankName_to_RankName());
	return names;
}

template <typename InputIterator>
void CreateOrderedSRGroups(InputIterator resultsBegin, InputIterator resultsEnd, 
		SRGroupContainer& orderedGroups, SortOption sopt)
{
	orderedGroups.clear();

	typedef std::vector<InputIterator> ResultIteratorsContainer;
	typedef std::map<Hashes::SHA1, ResultIteratorsContainer> SHA1Table;
	SHA1Table sha1Table;

	for(InputIterator i = resultsBegin; i != resultsEnd; ++i)
		sha1Table[i->hit.sha1].push_back(i);

	
	for(typename SHA1Table::iterator i = sha1Table.begin(); i != sha1Table.end(); ++i)
	{
		SearchResultGroup gr;
		gr.names = MakeRankedNames(i->second.begin(), i->second.end());
		gr.sources = i->second.size();
		assert(gr.names.size() > 0);
		if(gr.names.begin()->first.size() > 0)
			gr.alpha = gr.names.begin()->first[0];
		else gr.alpha = 0;
		const Search::Result& firstResult = **(i->second.begin());
		gr.fileSize = firstResult.hit.size;
		orderedGroups.push_back(gr);
	}

	switch(sopt.SortBy())
	{
	case Tags::sources:
		std::sort(orderedGroups.begin(), orderedGroups.end(),
	       		boost::bind(std::less<uint>(), boost::bind(&SearchResultGroup::sources, _1), 
				boost::bind(&SearchResultGroup::sources, _2)));
		break;
	case Tags::size:
		std::sort(orderedGroups.begin(), orderedGroups.end(),
			boost::bind(std::less<uint64>(), boost::bind(&SearchResultGroup::fileSize, _1), 
				boost::bind(&SearchResultGroup::fileSize, _2)));
		break;
	default:
		std::sort(orderedGroups.begin(), orderedGroups.end(),
			boost::bind(std::less<char>(), boost::bind(&SearchResultGroup::alpha, _1), 
				boost::bind(&SearchResultGroup::alpha, _2)));
	}

	if(sopt.Forward())
		std::reverse(orderedGroups.begin(), orderedGroups.end());

}

struct Writer
{
	Writer(Ui::Template* p): p_(p) {}
	template <typename T1, typename T2>
	void Put(const T1& key, const T2& value)
	{
		p_->Put(key, value);
	}
	Ui::Template* p_;
};

	
struct ShareWriter: public Writer
{
	ShareWriter(Ui::Template* p): Writer(p) {}

	void operator()(Share::ManagedInfo inf)
	{
		Put("name", inf.Name());
		Put("path", inf.Path());
		Put("size", Ui::HumanReadable(inf.Size()));
		Put("type", Ui::FileType(inf.Name()));
		Put("hits", inf.Hits());
		Put("requests", inf.Requests());
	}


};

struct SearchResultWriter: public Writer
{
	SearchResultWriter(Ui::Template* p, const Ui::Template& grp, ID sid): Writer(p), tplGroup_(grp), sid_(sid) 
	{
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
 
 		tplGroup_.Put("size", Ui::HumanReadable(g.fileSize));
 		tplGroup_.Put("type", fileType);
		tplGroup_.Put("sources", g.sources);

 		Put("name", tplGroup_);
 		Put("size", Ui::HumanReadable(g.fileSize));
 		Put("type", fileType);
		Put("sources", g.sources);
	}

	Ui::Template tplGroup_;
	ID sid_;
};

template <typename Iter, typename Output> void PagedOutput(uint page, uint perPage, Iter begin, Iter end, Output out)
{
	const uint lower = page * perPage;
	const uint upper = (page + 1) * perPage - 1;
	uint count = 0;
	for(Iter i = begin; i != end; ++i, ++count)
		if(count >= lower && count < upper) out(*i);
}

template <typename T> void MakePageIterators(uint page, T& begin, T& end)
{
}


} //namespace Ui

#endif //UICONTROLTOOLS_HPP

