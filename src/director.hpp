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

#ifndef DIRECTOR_HPP
#define DIRECTOR_HPP

#include <ctime>
#include <memory>

#include <boost/scoped_ptr.hpp>
#include <boost/shared_ptr.hpp>

#include "io.hpp"
#include "ip.hpp"
#include "guid.hpp"
#include "settings/storage.hpp"

class Gate;
class G2Net;
class HubCache;
class Security;
class TrafLimit;
class Discovery;
class Heartbeat;
class WebuiServer;
class FileManager;
class TrafManager;
class UpdatesWatch;
class TelnetServer;
class UploadManager;
class DownloadManager;

namespace Share 	{ class Manager; }
namespace Search 	{ class Manager; }
namespace History 	{ class Keeper; }
namespace Settings 	{ class Manager; }
namespace async_task 	{ class Server; }

class Director
{
private:
	ba::io_service& io_;

public:
	Director(ba::io_service&);
	~Director();

	ba::io_service& io();

	int run();
	void shutdown();
	void onTimer(std::time_t);

	Guid guid() const;
	const Settings::Storage* getSettings() const;

	void updateSettings();

	void onGiv(TcpSocketPtr pSock, ip::Endpoint endpoint, const std::string& message);
	void onGet(TcpSocketPtr pSock, ip::Endpoint endpoint, const std::string& message);

	void push(ip::Endpoint endpoint);

	boost::scoped_ptr <Settings::Manager> pSettingsMgr;
	boost::scoped_ptr <G2Net> pNet;
	boost::scoped_ptr <DownloadManager> pDownloadManager;
	boost::scoped_ptr <UploadManager> pUploadManager;
	boost::scoped_ptr <Search::Manager> pSearchMgr;
	boost::scoped_ptr <WebuiServer> pWebui;
	boost::scoped_ptr <TelnetServer> pTelnet;
	boost::scoped_ptr <FileManager> pFileManager;
	boost::scoped_ptr <Share::Manager> pShareManager;
	boost::scoped_ptr <HubCache> pHubCache;
	boost::scoped_ptr <async_task::Server> pTaskServer;
	boost::scoped_ptr <TrafManager> pDownloadTraf;
	boost::scoped_ptr <TrafManager> pUploadTraf;
	boost::scoped_ptr <History::Keeper> pHistory;
	boost::scoped_ptr <Security> pSecurity;
	boost::scoped_ptr <UpdatesWatch> pUpdates;
	boost::scoped_ptr <Discovery> pDiscovery;

	std::time_t now;
	std::time_t started;


private:
	void init();
	void startWebui();
	void startTelnet();
	void stop();
	//void LoadSettings();
	void loadHubs();

	boost::scoped_ptr <Gate> pGate_;
	std::auto_ptr<Heartbeat> pHeartbeat_;

	Guid guid_;
};

namespace app
{
	ba::io_service& io();
	const Settings::Storage* GetSettings();
	Settings::Manager* GetSettingsMgr();
	G2Net* GetNetwork();
	DownloadManager* GetDownloadMgr();
	UploadManager* GetUploadMgr();
	Search::Manager* GetSearchMgr();
	Share::Manager* GetShareMgr();
	HubCache* GetHubCache();
	async_task::Server* GetTaskServer();
	TrafManager* GetTraffIn();
	TrafManager* GetTraffOut();
	FileManager* GetFileMgr();
	WebuiServer* GetWebui();
	TelnetServer* GetTelnet();
	History::Keeper* GetHistory();
	UpdatesWatch* GetUpdatesWatch();
	Security* GetSecurity();

	void shutdown();
	void updateSettings();
	std::time_t now();
	std::time_t started();
	std::time_t since(std::time_t);
	Guid guid();
	ip::Endpoint selfEndpoint();
	bool isFirewalled();
} //namespace app

#endif //DIRECTOR_HPP

