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

#include "downloadmanager.hpp"
#include "settings.hpp"
#include "verbose.hpp"
#include <set>
#include <assert.h>
#include <boost/lexical_cast.hpp>
#include "filesystem.hpp"
#include "application.hpp"
#include <algorithm>
#include "sharemanager.hpp"
#include "filemap.hpp"

using boost::lexical_cast;
using FileSystem::ScanDirectory;

extern Verbose verb;

typedef DownloadManager::DownloadPtr DownloadPtr;

DownloadManager::DownloadManager(Application& app):
	app_(app)
{
}

bool CompareDownloads(DownloadPtr p1, DownloadPtr p2)
{
	const Download::StatusType s1 = p1->Status();
	const Download::StatusType s2 = p2->Status();

	if(s1 == Download::DONE || s1 == Download::ERROR || s1 == Download::CANCELED || s1 == Download::MOVE || s1 == Download::HASH)
		return true;

	if(s1 == Download::TRANSFER && (s2 == Download::TRANSFER || s2 == Download::QUEUED) && p1->Priority() >= p2->Priority())
		return true;

	if((s1 == Download::TRANSFER || s1 == Download::QUEUED) && (s2 == Download::TRANSFER || s2 == Download::QUEUED))
		return p1->Priority() > p2->Priority();

	return false;
}

void DownloadManager::Start()
{
	verb.bas << "Loading downloads" << verb.flush;
	typedef std::vector<std::string> FileNames;
	FileNames files;
	ScanDirectory(app_.pSettings->general.incomplete,
			std::back_inserter(files), false);

	for(FileNames::iterator i = files.begin(); i != files.end(); ++i) 
	{
		SFInfoPtr pInfo;
		FileMapPtr pFileMap;

		try
		{
			pInfo = app_.pShareMan->FindByPath(*i);
		}
		catch (ShareManager::NotFound& )
		{
			assert(!"fixme DownloadMan::start. Partial file not found in shareman");
		}
		
		DownloadPtr pDownload = DownloadPtr(new Download(app_, pInfo, pFileMap));
		assert(!"TODO download init");
		downloads_[idgen_.Get()] = pDownload;
	
	}	

	UpdateQueue();

	verb.bas << lexical_cast<std::string>(downloads_.size()) << " download(s) created." << verb.flush;
}

void DownloadManager::UpdateQueue()
{
/*
	std::stable_sort(downloads_.begin(), downloads_.end(), CompareDownloads);

	uint activeCount = settings.net.maxFiles;
	for(size_t i = 0; i < downloads_.size(); ++i)
	{
		Download::StatusType st = dlqueue_[i]->Status();
		if(activeCount > 0 && st == Download::QUEUED)
		{
			dlqueue_[i]->Resume();
			--activeCount;
		}
		else if (st == Download::TRANSFER)
		{
			if(activeCount > 0)
				--activeCount;
			else
				downloads_[i]->SetQueued();
		}
	}	
	*/
}


