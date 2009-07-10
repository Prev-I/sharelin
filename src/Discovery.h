/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Sharelin Project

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

#ifndef DISCOVERY_H
#define DISCOVERY_H

#include <vector>
#include <boost/algorithm/string.hpp>
#include <string>
#include "asyncsocket.h"
#include "thread.h"
#include "buffer.h"

enum GWCStatus { gs_untested, gs_alive, gs_banned };

class Discovery;

class GWebCache
{
public:
    std::string url;
    GWCStatus status;
    time_t last_query;
    
public:
    GWebCache(const std::string& u, time_t lastq, GWCStatus st = gs_untested);
    bool CanQuery(time_t t = 0);
};

class GWebCacheRequest: public AsyncSocket
{
protected:
    GWebCache* pCache;
    Discovery* pDiscovery;
    bool isUpdate;
    time_t tstart;
    Buffer in_buff;
    bool headers_received;
    std::vector<std::string> retr_urls;
    std::vector<std::string> retr_hosts;
    std::vector<std::string> retr_infos;

public:
    GWebCacheRequest(Discovery* disc, bool update = false);
    ~GWebCacheRequest();
    void Query(GWebCache* cache);
    void OnConnect();
    void OnReceive();
    void OnClose(int err);
    void Tic();
};


class Discovery
{
public:
	bool running;
	std::vector<GWebCache*> caches;
	std::vector<GWebCache*> banned_caches;
	time_t last_query;
	GWebCacheRequest* pRequest;

public:
	Discovery();
	~Discovery();
	void AddCache(const std::string& u, GWCStatus s = gs_untested, time_t lastq = 0);
	void Tic();
	void Start();
	void Query();
	void LoadDefault();
	GWebCache* GetRandomAliveGWC(GWebCache* except = 0);
	
	void OnRequestComplete(GWebCache* cache);  // 
	void OnRequestFailed(GWebCache* cache, const std::string& reason);
	
};

#endif
