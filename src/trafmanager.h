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
#ifndef TRAFMANAGER_H
#define TRAFMANAGER_H

#include <map>
#include "thread.h"

class AsyncSocket;

namespace SocketType {
	enum {G2, UPLOAD, DOWNLOAD, UDPTR, UNMANAGED};
	//UDPTR -- udp transceiver
	//UNMANAGED -- just get bw stats, no bw managing. For queued and other idle sockets.
}

class TrafManager {
	Mutex mx;
	std::map<AsyncSocket*, int> sockets;
	bool allow_uploads;
	bool allow_downloads;
	int average_in, average_out;
	
public:
	void Register(AsyncSocket* p_askt, int type);
	void Erase(AsyncSocket* p_askt);
	void Tic();
	bool AllowUpload();
	bool AllowDownload();
	TrafManager();
	int GetAvrIn();
	int GetAvrOut();
	
};

#endif //TRAFMANAGER_H
