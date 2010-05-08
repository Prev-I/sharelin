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
		DownloadPtr pDownload = DownloadPtr(new Download(app_));
		try { pDownload->Open(*i); }
		catch (Download::Impossible& )
		{
			verb.bas << "Can't create download for file: " << *i << verb.flush;
			continue;
		}
		ID id = idgen_.Get();
		pDownload->GetSFInfo()->partial = id;
		downloads_.push_back(pDownload);
	}	

	UpdateQueue();

	verb.bas << lexical_cast<std::string>(downloads_.size()) << " download(s) created." << verb.flush;
}

void DownloadManager::UpdateQueue()
{

	std::stable_sort(downloads_.begin(), downloads_.end(), CompareDownloads);
	uint active = app_.pSettings->net.maxFiles;

	std::size_t i = 0;
	for(i = 0; i < downloads_.size() && active; ++i)
	{
		DownloadPtr p = downloads_[i];
		if(p->Status() == Download::QUEUED)
			p->Resume();
		if(p->Status() == Download::TRANSFER)
			--active;
	}

	for(; i < downloads_.size(); ++i)
	{
		DownloadPtr p = downloads_[i];
		if(p->Status() == Download::TRANSFER)
			p->SetQueued();
	}
}


