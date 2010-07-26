/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov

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

#include "uicommons.h"
#include "sharemanager.h"
#include <boost/bind.hpp>
#include <functional>
#include <algorithm>
#include "misc.h"
#include "searchmanager.h"
#include "downloadmanager.h"
#include <stdexcept>
#include "link.h"
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "settings.h"
#include <stdio.h>

using namespace ui;

extern ShareManager share_manager;
extern SearchManager search_manager;
extern DownloadManager download_manager;
extern Settings settings;
extern StatisticsManager statisticsManager;

struct SF_to_SFStats
{
	SharedFileStats operator()(const SharedFile& sf)
	{
		SharedFileStats f;
		f.name = sf.name;
		f.size = sf.size;
		f.hits = sf.hits;
		f.requests = sf.requests;
		return f;
	}
};

struct TempRankName
{
	std::string name;
	ID id;
	uint counter;
	TempRankName(): id(0), counter(0) {}
};

struct DLSortInfo 
{
	DLSortInfo() {}
	DLSortInfo(ID id_, const DownloadInfo& inf)
	{
		id = id_;
		done = ui::Progress(inf.file_map->BytesInParts(FP_VALID | FP_FULL), inf.file_size);
		name = inf.file_name;
		size = inf.file_size;
		sources = inf.downloaders.size();
		rate = inf.avr_in;
		priority = inf.priority;
	}

	ID id;
	uint done;
	std::string name;
	uint64 size;
	uint sources;
	uint rate;
	byte priority;

};


bool operator< (const TempRankName& r1, const TempRankName& r2)
{
	return r1.counter > r2.counter;
}

struct TempRankName_to_RankName
{
	ui::SearchResultGroup::NameIdPair operator()(const TempRankName& tmp)
	{
		ui::SearchResultGroup::NameIdPair x;
		x.first = tmp.name;
		x.second = tmp.id;
		return x;
	}
};

typedef std::vector<srch::ResultList::iterator> ResultIterators;

ui::SearchResultGroup::RankedNames MakeRankedNames(const ResultIterators& ri)
{
	std::map<std::string, TempRankName> rankTop;
	for(ResultIterators::const_iterator i = ri.begin(); i != ri.end(); ++i)
	{
		const srch::Result& result = **i;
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
	
	ui::SearchResultGroup::RankedNames names;
	std::transform(tempRanks.begin(), tempRanks.end(), std::back_inserter(names), TempRankName_to_RankName());
	return names;
}

ui::SFStatsContainer ui::GetOrderedSFStatistics(const SortOptions& sopt) 
{
	SFStatsContainer v;
	share_manager.Dump(std::back_inserter(v), SF_to_SFStats());
	if(ToLower(sopt.sortby) == "size")
		std::sort(v.begin(), v.end(), boost::bind(std::less<uint64>(), boost::bind(&SharedFileStats::size, _1), boost::bind(&SharedFileStats::size, _2)));
	else if(ToLower(sopt.sortby) == "hits")
		std::sort(v.begin(), v.end(), boost::bind(std::less<uint>(), boost::bind(&SharedFileStats::hits, _1), boost::bind(&SharedFileStats::hits, _2)));
	else if(ToLower(sopt.sortby) == "requests")
		std::sort(v.begin(), v.end(), boost::bind(std::less<uint>(), boost::bind(&SharedFileStats::requests, _1), boost::bind(&SharedFileStats::requests, _2)));
	else
		std::sort(v.begin(), v.end(), boost::bind(std::less<std::string>(), boost::bind(&SharedFileStats::name, _1), boost::bind(&SharedFileStats::name, _2)));

	if(!sopt.forward)
		std::reverse(v.begin(), v.end());

	return v;
}

ui::IDList ui::GetOrderedDownloadsIDs(const SortOptions& sopt)
{
	typedef std::vector<DLSortInfo> InfoVector;

	InfoVector v;

	IDList ids;
	download_manager.DumpIDs(std::back_inserter(ids));
	for(IDList::iterator i = ids.begin(); i != ids.end(); ++i)
	{
		DownloadInfo inf;
		if(download_manager.GetDownloadInfo(*i, inf))
			v.push_back(DLSortInfo(*i, inf));
	}
	ids.clear();

	if(ToLower(sopt.sortby) == "done")
		std::sort(v.begin(), v.end(), boost::bind(std::less<uint>(), boost::bind(&DLSortInfo::done, _1), boost::bind(&DLSortInfo::done, _2)));
	else if(ToLower(sopt.sortby) == "size")
		std::sort(v.begin(), v.end(), boost::bind(std::less<uint64>(), boost::bind(&DLSortInfo::size, _1), boost::bind(&DLSortInfo::size, _2)));
	else if(ToLower(sopt.sortby) == "rate")
		std::sort(v.begin(), v.end(), boost::bind(std::less<uint>(), boost::bind(&DLSortInfo::rate, _1), boost::bind(&DLSortInfo::rate, _2)));
	else if(ToLower(sopt.sortby) == "sources")
		std::sort(v.begin(), v.end(), boost::bind(std::less<uint>(), boost::bind(&DLSortInfo::sources, _1), boost::bind(&DLSortInfo::sources, _2)));
	else if(ToLower(sopt.sortby) == "name") 
		std::sort(v.begin(), v.end(), boost::bind(std::less<std::string>(), boost::bind(&DLSortInfo::name, _1), boost::bind(&DLSortInfo::name, _2)));
	else if(ToLower(sopt.sortby) == "priority") 
		std::sort(v.begin(), v.end(), boost::bind(std::less<byte>(), boost::bind(&DLSortInfo::priority, _1), boost::bind(&DLSortInfo::priority, _2)));

	std::transform(v.begin(), v.end(), std::back_inserter(ids), boost::bind(&DLSortInfo::id, _1));

	if(!sopt.forward)
		std::reverse(ids.begin(), ids.end());

	return ids;
}

bool ui::GetOrderedSRGroups(ID sid, ui::SRGroupContainer& orderedGroups, const ui::SortOptions& sopt)
{
	Search::Ptr pSearch = search_manager.GetSearch(sid);
	if(!pSearch)
		return false;

	orderedGroups.clear();

	srch::ResultList results = pSearch->GetResults();
	
	typedef std::map<Hashes::SHA1, ResultIterators> SHA1Table;
	SHA1Table sha1Table;
	for(srch::ResultList::iterator iResult = results.begin(); iResult != results.end(); ++iResult)
		sha1Table[iResult->hit.sha1].push_back(iResult);

	for(SHA1Table::iterator i = sha1Table.begin(); i != sha1Table.end(); ++i)
	{
		SearchResultGroup gr;
		gr.names = MakeRankedNames(i->second);
		gr.sources = i->second.size();
		assert(gr.names.size() > 0);
		assert(gr.names.begin()->first.size() > 0);
		gr.alpha = gr.names.begin()->first[0];
		const srch::Result& firstResult = **(i->second.begin());
		gr.fileSize = firstResult.hit.size;
		orderedGroups.push_back(gr);
	}

	if(ToLower(sopt.sortby) == "sources")
		std::sort(orderedGroups.begin(), orderedGroups.end(),
			       	boost::bind(std::less<uint>(), boost::bind(&SearchResultGroup::sources, _1), boost::bind(&SearchResultGroup::sources, _2)));
	else if(ToLower(sopt.sortby) == "size")
		std::sort(orderedGroups.begin(), orderedGroups.end(),
				boost::bind(std::less<uint64>(), boost::bind(&SearchResultGroup::fileSize, _1), boost::bind(&SearchResultGroup::fileSize, _2)));
	else
		std::sort(orderedGroups.begin(), orderedGroups.end(),
				boost::bind(std::less<char>(), boost::bind(&SearchResultGroup::alpha, _1), boost::bind(&SearchResultGroup::alpha, _2)));

	if(!sopt.forward)
		std::reverse(orderedGroups.begin(), orderedGroups.end());

	return true;
}


std::string ui::RankedNumber(int64 x, const std::string& separator)
{
	std::string s = ToString(x);
	std::string ss;
	for(int i = s.size() - 1, j = 1; i >= 0; --i, ++j) {
		ss.insert(0, 1, s[i]);
		if(j % 3 == 0 && i > 0)
			ss = separator + ss;
	}
	return ss;	
}

std::string ui::HumanReadable(int64 x)
{
	std::string format;
	long double y = x;
	char buf[20];
	memset(buf, 0, 20);
	if(x < 1000) sprintf(buf, "%llu B", x);
	else if (x < 1024*1024) sprintf(buf, "%0.2Lf KB", y / 1024);
	else if (x < 1024*1024*1024) sprintf(buf, "%0.2Lf MB", y / (1024 * 1024));
	else sprintf(buf, "%0.2Lf GB", y / (1024 * 1024 * 1024));
	return std::string(buf);
}

int64 ui::GetSizeValue(const char* str) 
{
	int64 val;
	if(sscanf(str, "%llu", &val) != 1) return -1;
	
	if(strstr(str, "kb")) return val * 1024;
	else if(strstr(str, "mb")) return val * 1024 * 1024;
	
	return val;
}

uint ui::Progress(uint64 n, uint64 total)
{
	return total == 0 ? 0 : 100 * n / total;
}

ID ui::DownloadWithLink(const std::string& link)
{
	DownloadRequest rq;

	if(!TranslateLink(link, rq))
		throw std::runtime_error("Bad link format");

	ID id = download_manager.CreateDownload(rq);
	if(id == 0) 
		throw std::runtime_error("Invalid parameters (perhaps we have already this download) or there is no space on disk");
	return id;
}

ID ui::DownloadWithSearch(ID sid, ID rid)
{
	Search::Ptr pSearch = search_manager.GetSearch(sid);
	if(!pSearch)
		throw std::runtime_error("Bad search id");

	srch::ResultList results = pSearch->GetResults();
	for(srch::ResultList::iterator i = results.begin(); i != results.end(); ++i)
		if(i->id == rid)
		{
			srch::Hit hit = i->hit;
			DownloadRequest rq;
			rq.base_name = hit.dn;
			rq.sha1 = hit.sha1;
			rq.md5 = hit.md5;
			rq.ttr = hit.ttr;
			rq.ed2k = hit.ed2k;
			rq.bp = hit.bp;
			rq.size = hit.size;
			ID id = download_manager.CreateDownload(rq);
			if(id == 0) 
				throw std::runtime_error("Invalid parameters (perhaps we have already this download) or there is no space on disk");
			return id;
		}
	throw std::runtime_error("Bad result id");
}

ui::IncomingFilesType ui::GetOrderedIncomingFiles(const ui::SortOptions& sopt)
{
	ui::IncomingFilesType files;
	std::set<std::string> names;
	FindFiles(settings.general.complete_folder, names, false, 0);
	for(std::set<std::string>::iterator i = names.begin(); i != names.end(); ++i)
	{
		int fd = open(i->c_str(), O_RDONLY);
		if(fd >= 0) 
		{
			IncomingFile f;
			f.name = RelativeName(*i);
			f.size = lseek(fd, 0, SEEK_END);
			close(fd);
			files.push_back(f);
		}
	}

	if(ToLower(sopt.sortby) == "name")
		std::sort(files.begin(), files.end(), 
				boost::bind(std::less<std::string>(), boost::bind(&IncomingFile::name, _1), boost::bind(&IncomingFile::name, _2)));
	else if(ToLower(sopt.sortby) == "size")
		std::sort(files.begin(), files.end(), boost::bind(std::less<uint64>(), boost::bind(&IncomingFile::size, _1), boost::bind(&IncomingFile::size, _2)));

	if(!sopt.forward)
		std::reverse(files.begin(), files.end());

	return files;
}
/*
Statistics::UploadedFilesType ui::GetOrderedUploadedFiles(const ui::SortOptions& sopt)
{
	Statistics::UploadedFilesType files = statisticsManager.GetStatistics().recentlyUploaded;

	typedef Statistics::UploadedFile UploadedFile;
	if(ToLower(sopt.sortby) == "nick")
		std::sort(files.begin(), files.end(), boost::bind(std::less<std::string>(),
					boost::bind(&UploadedFile::nick, _1), boost::bind(&UploadedFile::nick, _2)));
	else if(ToLower(sopt.sortby) == "file")
		std::sort(files.begin(), files.end(), boost::bind(std::less<std::string>(),
					boost::bind(&UploadedFile::file, _1), boost::bind(&UploadedFile::file, _2)));
	else if(ToLower(sopt.sortby) == "sent")
		std::sort(files.begin(), files.end(), boost::bind(std::less<uint64>(),
					boost::bind(&UploadedFile::bytesSent, _1), boost::bind(&UploadedFile::bytesSent, _2)));
	else if(ToLower(sopt.sortby) == "ip")
		std::sort(files.begin(), files.end(), boost::bind(std::less<uint32>(),
					boost::bind(&UploadedFile::ip, _1), boost::bind(&UploadedFile::ip, _2)));

	if(!sopt.forward)
		std::reverse(files.begin(), files.end());

	return files;
}
*/
std::string ui::FormatExtensions(const srch::Criteria::FileExtensionsType& extensions)
{
	std::string s;
	for(srch::Criteria::FileExtensionsType::iterator i = extensions.begin(); i != extensions.end(); ++i)
		s += *i + ", ";
	if(s.size() >= 2)
		s.erase(s.size() - 2);
	return s;
}

