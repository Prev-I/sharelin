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

#ifndef DOWNLOAD_HPP
#define DOWNLOAD_HPP

#include "sharedfileinfo.hpp"
#include "types.hpp"
#include "structures.hpp"
#include <stdexcept>
#include "asynctask.hpp"
#include <boost/shared_ptr.hpp>
#include <set>
#include <map>

namespace FileIntegrity { class FileMap; }
class Application;
class AsyncHash;
class Downloader;

class Download
{
	typedef boost::shared_ptr<Downloader> DownloaderPtr;
public:
	typedef boost::shared_ptr<FileIntegrity::FileMap> FileMapPtr;

	enum StatusType {TRANSFER, HASH, MOVE, DONE, PAUSED, QUEUED, STOPPED, ERROR, CANCELED};
	Download(Application& app);

	StatusType Status() const { return status_; }
	byte Priority() const { return priority_; }
	SFInfoPtr GetSFInfo() const { return pFileInfo_; }
	void Open(const std::string& path);
	void Resume();
	void SetQueued();
	void OnTimer();
	void Detach(DownloaderPtr, int);
	void OnIdle(DownloaderPtr);
	FileMapPtr GetFileMap() { return pFileMap_; }
	void AddSource(const SourceHost& host);
	void OnFileSize(file_offset_t size);
	void SaveParams();

private:
	typedef std::set<AsyncTask::Ptr> HashTasksContainer;
	typedef std::set<DownloaderPtr> DownloadersContainer;
	typedef std::map<GUID, SourceHostEx> SourcesContainer;

	void LoadParams();
	void CloseDownloaders();
	void CancelTasks();
	std::string InfPath();

	Application& app_;
	StatusType status_;
	SFInfoPtr pFileInfo_;
	uint priority_;
	HashTasksContainer hashTasks_;
	DownloadersContainer downloaders_;
	FileMapPtr pFileMap_;
	SourcesContainer sources_;
};


#endif //DOWNLOAD_HPP

