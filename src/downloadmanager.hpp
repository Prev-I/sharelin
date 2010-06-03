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

#ifndef DOWNLOADMANAGER_HPP
#define DOWNLOADMANAGER_HPP

#include "types.hpp"
#include <vector>
#include "idgen.hpp"
#include "decl/download.hpp"
#include "io.hpp"

class Application;
class DownloadRequest;

class DownloadManager
{
public:
	DownloadManager(Application& app);
	DownloadPtr Create(const DownloadRequest& request);
	void Start();
	void Shutdown();
	void Update();
	void OnTimer();
	void Detach(DownloadPtr);

	DownloadPtr Get(ID);

	template <typename T>
	void Dump(T out)
	{
		std::copy(downloads_.begin(), downloads_.end(), out);
	}

	/*
	bool GetDownloadInfo(ID id, DownloadInfo& info);
	uint CreateDownload(DownloadRequest rq);
	void AddDownloadName(uint id, const std::string name);
	void Tic();
	DownloadManager();
	void RequestPush(const GUID& guid, const address4& addr);
	bool Cancel(uint id);
	void Shutdown();
	bool Pause(ID id);
	bool Resume(ID id);
	bool SetPriority(ID id, byte priority);
	void Start();
	bool HandleGIV(const GUID& guid, AsyncSocket* p_askt);
	int CountDownloads();
	int CountDownloaders();
	void OnSettingsUpdated();
	*/

/*	template <typename T>
	void DumpIDs(T begin)
	{
		for(DownloadsContainer::iterator i = downloads_.begin(); i != downloads_.end(); ++i)
			*begin++ = (*i)->GetSFInfo()->partial;
	}
	*/
private:
	typedef std::vector<DownloadPtr> DownloadsContainer;


	Application& app_;
	DownloadsContainer downloads_;
	Misc::IDGenerator idgen_;
};
#endif //DOWNLOADMANAGER_HPP

