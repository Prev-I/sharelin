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

#ifndef GATEKEEPER_H
#define GATEKEEPER_H
#include "asyncsocket.h"
#include "thread.h"
#include <vector>

class Speaker;

class Gatekeeper: public AsyncSocket {
	std::vector<Speaker*> speakers;
	Mutex mx;
	
protected:
	void OnAccept(int skt);
	
public:
	void Tic();
	Gatekeeper();
	void OnHEAD(AsyncSocket* p_askt);
	void OnGET(AsyncSocket* p_askt);
	void OnGIV(GUID guid, AsyncSocket* p_askt);
	void Connect(int32 ip, int16 port, GUID guid);
	bool Start();
	void Shutdown();
	~Gatekeeper();
};


#endif //GATEKEEPER_H
