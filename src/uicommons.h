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

#ifndef UICOMMONS_H
#define UICOMMONS_H

#include <string>
#include "types.h"
#include <vector>
#include "statistics.h"
#include "searchmanager.h"

namespace ui
{
	struct SharedFileStats
	{
		std::string name;
		int64 size;
		uint hits;
		uint requests;
	};

	struct SearchResultGroup
	{
		typedef std::pair<std::string, ID> NameIdPair;
		typedef std::vector<NameIdPair> RankedNames;
		uint64 fileSize;
		uint sources;
		RankedNames names;
		char alpha;
	};

	struct SortOptions
	{
		SortOptions(): forward(false) {}
		SortOptions(const std::string& sb, bool f): sortby(sb), forward(f) {}
		std::string sortby;
		bool forward;
	};

	struct IncomingFile
	{
		std::string name;
		uint64 size;
	};

	typedef std::vector<SharedFileStats> SFStatsContainer;
	typedef std::vector<SearchResultGroup> SRGroupContainer;
	typedef std::vector<IncomingFile> IncomingFilesType;
	typedef std::vector<ID> IDList;

	SFStatsContainer GetOrderedSFStatistics(const SortOptions& sopt);
	bool GetOrderedSRGroups(ID sid, SRGroupContainer& orderedGroups, const SortOptions& sopt);

	std::string RankedNumber(int64 x, const std::string& separator);
	std::string HumanReadable(int64 x);
	int64 GetSizeValue(const char* str);
	uint Progress(uint64 n, uint64 total);
	ID DownloadWithSearch(ID sid, ID rid);
	ID DownloadWithLink(const std::string& link);
	IDList GetOrderedDownloadsIDs(const SortOptions& sopt);
	IncomingFilesType GetOrderedIncomingFiles(const SortOptions& sopt);
	std::string FormatExtensions(const srch::Criteria::FileExtensionsType& extensions);
	//Statistics::UploadedFilesType GetOrderedUploadedFiles(const SortOptions& sopt);
};


#endif //UICOMMONS_H

