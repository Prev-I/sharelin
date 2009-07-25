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

#include "uploadmanager.h"
#include "settings.h"
#include "verbose.h"
#include "trafmanager.h"
#include "uploader.h"
#include "misc.h"
#include "uploader.h"

extern Settings settings;
extern TrafManager traf_manager;

UploadManager::UploadManager()
{
	queue_size = 0;
	period_queue_moving.SetSeconds(settings.net.poll_min);
}

void UploadManager::Tic()
{
	MLock lock(mx_net);
	std::vector<Uploader*>::iterator i;
	
	//Tics
	for(i = uploaders.begin(); i != uploaders.end(); i++)
		(*i)->Tic();
	
	//Delete closed uploaders
	for(uint j = 0; j < uploaders.size();) {
		if(uploaders[j]->IsClosed()) {
			UploadInfo inf = uploaders[j]->GetUploadInfo();
			AddToHistory(inf.file_name, inf.size, inf.ip, inf.nick);
			
			//if in queue:
			if(uploaders.size() - j <= queue_size)
				queue_size--;
			
			delete uploaders[j];
			uploaders.erase(uploaders.begin() + j);
		}
		else 
			j++;
	}
	
	//Try to move queue
	if(period_queue_moving.Set()) {
		int active = uploaders.size() - queue_size;
		if(queue_size && traf_manager.AllowUpload() && active < settings.net.max_uploads)
			queue_size--;
	}
	
	//Inform uploaders about their queue position
	for(uint j = 0; j < uploaders.size(); j++) {
		uint from_end = uploaders.size() - j;
		uint queue_pos = from_end <= queue_size ? from_end : 0;
		uploaders[j]->SetQueuePos(queue_pos, queue_size);
	}
}

void UploadManager::Shutdown()
{
	mx_net.Lock();
	std::vector<Uploader*> vec = uploaders;
	mx_net.Unlock();
	
	for(uint i = 0; i < vec.size(); i++) 
		vec[i]->Close();

}

int UploadManager::CountUploads()
{
	MLock lock(mx_net);
	return uploaders.size();
}

int UploadManager::QueueSize()
{
	return queue_size;
}

void UploadManager::AddToHistory(const std::string& fname, int64 size, int32 ip, const std::string& nick)
{
	if(size == 0) return;
	
	MLock lock(mx_history);
	History::iterator ih;
	for(ih = history.begin(); ih != history.end(); ih++) 
		if(ih->file_name == fname && ih->ip == ip && ih->nick == nick) 
			break;
	
	if(ih == history.end()) {
		HistoryItem item;
		item.file_name = fname;
		item.nick = nick;
		item.ip = ip;
		item.size = size;
		history.push_front(item);
	}
	else {
		ih->size += size;
	}
	
}

bool UploadManager::PrecreateUploader()
{
	//We will allow upload only if we have some space in queue
	int active = uploaders.size() - queue_size;
	int max_active = settings.net.max_uploads;
	
	if(queue_size < settings.net.queue_size) { //TODO max_queued can be == 0
		if(queue_size || active == max_active || !traf_manager.AllowUpload()) {
			queue_size++;
			verb.bas << "Uploader queued. Queue size: " <<  ToString(queue_size) << verb.flush;
		}
		return true;
	}
	
	return false;
	
}

UploadManager::History UploadManager::GetHistory()
{
	MLock lock(mx_history);
	return history;
}

std::vector<UploadInfo> UploadManager::GetUploadsInfo()
{
	std::vector<UploadInfo> vec;
	MLock lock(mx_net);
	std::vector<Uploader*>::iterator i;
	for(i = uploaders.begin(); i != uploaders.end(); i++){
		vec.push_back((*i)->GetUploadInfo());
	}
	return vec;
}

bool UploadManager::HandleRequest(AsyncSocket* p_askt)
{
	//std::cout << uploaders.size() << " " << queue_size << std::endl;
	MLock lock(mx_net);

	int count = 0;
	
	std::vector<Uploader*>::iterator i;
	for(i = uploaders.begin(); i != uploaders.end(); i++){
		if((*i)->GetHostIp() == p_askt->GetHostIp())
			count++;
	}
	
	if(count >= settings.net.uploads_per_host) return false;
	
	if(PrecreateUploader()) {
		Uploader* p = new Uploader(p_askt);
		p->SetQueuePos(queue_size, queue_size);
		uploaders.push_back(p);
		
		return true;
	}
	
	return false;
}
