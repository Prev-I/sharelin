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

#include "trafmanager.h"
#include "settings.h"
#include "asyncsocket.h"
#include <iostream>

extern Settings settings;

TrafManager::TrafManager()
{
	allow_uploads = true;
	allow_downloads = true;
}
void TrafManager::Register(AsyncSocket* p_askt, int type)
{
	MLock lock(mx);
	sockets[p_askt] = type;
}

void TrafManager::Erase(AsyncSocket* p_askt)
{
	MLock lock(mx);
	sockets.erase(p_askt);
}

void TrafManager::Tic()
{
	int max_in = settings.net.max_bw_in;
	int cur_in = 0;
	int max_out = settings.net.max_bw_out;
	int cur_out = 0;
	
	int total_downloads = 0;
	int total_uploads = 0;
	int total_g2clients = 0;
	
	MLock lock(mx);
	
	allow_uploads = true;
	allow_downloads = true;
	
	//count connection types and get current bandwidth
	for(std::map<AsyncSocket*, int>::iterator i = sockets.begin(); i != sockets.end(); i++) {
		cur_in += i->first->GetAvrIn();
		cur_out += i->first->GetAvrOut();
		switch(i->second) {
			case SocketType::DOWNLOAD:
				total_downloads++;
				break;
			case SocketType::UPLOAD:
				total_uploads++;
				break;
			case SocketType::G2:
				total_g2clients++;
				break;
		}
	}
	
	int unused_in = max_in > cur_in ? max_in - cur_in : 0;
	int unused_out = max_out > cur_out ? max_out - cur_out : 0;
	
	//if unused is less than 5% of max, disallow
	if(unused_in < float(max_in * 0.05)) allow_downloads = false; 
	if(unused_out < float(max_out * 0.05)) allow_uploads = false; 
	
	for(std::map<AsyncSocket*, int>::iterator i = sockets.begin(); i != sockets.end(); i++) {
		switch(i->second) {
			case SocketType::DOWNLOAD: {
				if(unused_in) {
					int x = i->first->GetAvrIn() + unused_in / total_downloads; 
					i->first->SetMaxIn(x);
				}
			}
			break;
			
			case SocketType::UPLOAD: {
				if(unused_out) {
					int x = i->first->GetAvrOut() + unused_out / total_uploads; 
					i->first->SetMaxOut(x);
				}
			}
			break;
		}
	}
	
	average_in = cur_in;
	average_out = cur_out;
}

int TrafManager::GetAvrIn()
{
	return average_in;
}

int TrafManager::GetAvrOut()
{
	return average_out;
}

bool TrafManager::AllowUpload()
{
	MLock lock(mx);
	return allow_uploads;
}

bool TrafManager::AllowDownload()
{
	MLock lock(mx);
	return allow_downloads;
}
