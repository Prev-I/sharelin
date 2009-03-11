/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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

#ifndef UPLOADMANAGER_H
#define UPLOADMANAGER_H
#include <vector>
#include "thread.h"
#include "period.h"
#include "uploader.h"
#include <list>

class Uploader;
class Sharelin;
class Lib;
class AsyncSocket;

class UploadManager {
public:
	struct HistoryItem {
		std::string nick;
		std::string file_name;
		int32 ip;
		int64 size;
	};
	
	typedef std::list <HistoryItem> History;
	
private:
	std::vector<Uploader*> uploaders;
	int queue_size;
	Mutex mx_net;
	Period period_queue_moving;
	History history;
	Mutex mx_history;
	bool PrecreateUploader();

public:
	void AddToHistory(const std::string& fname, int64 size, int32 ip, const std::string& nick);
	void GetUploadsInfo(std::vector<UploadInfo>& vec);
	bool HandleRequest(AsyncSocket* p_askt);
	UploadManager();
	void Tic();
	History GetHistory();
	void Shutdown();
	int CountUploads();
	int QueueSize();
};


#endif //UPLOADMANAGER_H




