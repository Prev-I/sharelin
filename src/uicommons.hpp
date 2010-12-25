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

#ifndef UICOMMONS_HPP
#define UICOMMONS_HPP

#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <assert.h>
#include <algorithm>

#include <boost/algorithm/string.hpp>
#include <boost/bind.hpp>

#include "types.hpp"
#include "hashes.hpp"
#include "ui/tag.hpp"
#include "ui/sortprefs.hpp"
#include "searchdefs.hpp"
#include "netfwd.hpp"

namespace Ui {


	/*
	struct SharedFileStats
	{
		std::string name;
		int64 size;
		uint hits;
		uint requests;
	};



	struct IncomingFile
	{
		std::string name;
		uint64 size;
	};

	typedef std::vector<SharedFileStats> SFStatsContainer;
	typedef std::vector<IncomingFile> IncomingFilesType;
	typedef std::vector<ID> IDList;

	SFStatsContainer GetOrderedSFStatistics(const SortOptions& sopt);

	ID DownloadWithSearch(ID sid, ID rid);
	ID DownloadWithLink(const std::string& link);
	IDList GetOrderedDownloadsIDs(const SortOptions& sopt);
	IncomingFilesType GetOrderedIncomingFiles(const SortOptions& sopt);
	std::string FormatExtensions(const srch::Criteria::FileExtensionsType& extensions);
	//Statistics::UploadedFilesType GetOrderedUploadedFiles(const SortOptions& sopt);
	*/
}; //namespace Ui


#endif //UICOMMONS_HPP

