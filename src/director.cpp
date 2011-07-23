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

#include <string>
#include <stdexcept>

#include <boost/bind.hpp>

#include "director.hpp"
#include "g2net.hpp"
#include "downloadmanager.hpp"
#include "searchmanager.hpp"
#include "webuiserver.hpp"
#include "filemanager.hpp"
#include "sharemanager.hpp"
#include "settings.hpp"
#include "appdefs.hpp"
#include "env.hpp"
#include "io.hpp"
#include "filesystem.hpp"
#include "hubcache.hpp"
#include "asynctaskserver.hpp"
#include "uploadmanager.hpp"
#include "discovery.hpp"
#include "history.hpp"
#include "trafmanager.hpp"
#include "updateswatch.hpp"
#include "security.hpp"
#include "telnetserver.hpp"
#include "settings.hpp"
#include "log.hpp"
#include "gate.hpp"
#include "heartbeat.hpp"

namespace {
Director* pDirector = 0;

const std::time_t HANDLE_LOG_PERIOD = 60;

template <typename T>
void startService(T& s, const std::string& name)
{
	logger::bas << "Starting " << name << std::endl;
	try
	{
		s->start();
	}
	catch(std::exception& e)
	{
		logger::bas << "Couldn't start " << name << " because of error: " << e.what() << std::endl;
		throw;
	}
}

} //namespace

Director::Director(ba::io_service& io):
	io_(io),
	pSettingsMgr(new Settings::Manager),
	pNet(new G2Net(this)),
	pDownloadManager(new DownloadManager),
	pUploadManager(new UploadManager),
	pSearchMgr(new Search::Manager),
	pWebui(new WebuiServer(io_)),
	pTelnet(new TelnetServer(io_)),
	pFileManager(new FileManager),
	pShareManager(new Share::Manager()),
	pHubCache(new HubCache(10000)),
	pTaskServer(new async_task::Server(io_, 5)),
	pDownloadTraf(new TrafManager),
	pUploadTraf(new TrafManager),
	pHistory(new History::Keeper),
	pSecurity(new Security),
	pUpdates(new UpdatesWatch(io_)),
	pDiscovery(new Discovery(io_)),
	pGate_(new Gate(this)),
	pHeartbeat_(new Heartbeat(this, 100))
{
	pDirector = this;
}

Director::~Director()
{
}

Guid Director::guid() const 
{
	return guid_;
}

const Settings::Storage* Director::getSettings() const
{ 
	return pSettingsMgr->GetStorage(); 
}

void Director::push(ip::Endpoint endpoint)
{
	pGate_->push(endpoint);
}

void Director::onGiv(TcpSocketPtr pSock, ip::Endpoint endpoint, const std::string& message)
{
	logger::adv << "Got GIV request from " << endpoint << std::endl;
	try
	{
		pDownloadManager->onGiv(pSock, endpoint, message);
		logger::adv << "Accepted GIV request from " << endpoint << std::endl;
	}
	catch(std::exception& e)
	{
		logger::adv << "Couldn't accept GIV request from " << endpoint << " => " << e.what() << std::endl;
	}
}

void Director::onGet(TcpSocketPtr pSock, ip::Endpoint endpoint, const std::string& message)
{
	logger::adv << "Got GET request from " << endpoint << std::endl;
	try
	{
		pUploadManager->onGet(pSock, endpoint, message);
	}
	catch(std::exception& e)
	{
		logger::adv << "Couldn't accept GET request from " << endpoint << " => " << e.what() << std::endl;
	}
}

void Director::updateSettings()
{
	pSettingsMgr->Save();
	pDownloadTraf->SetShare(app::GetSettings()->net.maxBwIn * 0.95);
	pUploadTraf->SetShare(app::GetSettings()->net.maxBwOut * 0.95);
	pWebui->UpdateSettings();
}

void Director::startWebui()
{
	const uint port = app::GetSettings()->webui.port;
	if(port == 0) return;

	logger::bas << "Starting web ui on port " << port << std::endl;
	pWebui->Start();
	//pWebui->GetPrefs().sorting.Update(Ui::Tags::sres, Ui::Tags::sources);
}

void Director::startTelnet()
{
	const uint port = app::GetSettings()->telnet.port;
	if(port == 0) return;

	logger::bas << "Starting telnet on port " << port << std::endl;
	pTelnet->Start();
	//pTelnet->GetPrefs().sorting.Update(Ui::Tags::sres, Ui::Tags::sources);
}

void Director::loadHubs()
{
	const std::string hubsFile = app::home() + "/hubs.dat";

	if(!FileSystem::Exists(hubsFile)) return;

	logger::bas << "Loading hubs list" << std::endl;
	try 
	{ 
		pHubCache->Load(app::home() + "/hubs.dat"); 
		logger::bas << "Hub cache size: " << pHubCache->Size() << std::endl;
	}
	catch (std::exception& e)
	{
		logger::bas << "Couldn't load hubs list: " << e.what() << std::endl;
	}
}

void Director::init()
{
	started = std::time(0);
	guid_.generate();

	logger::bas << "Starting " << app::name << std::endl;

	pSettingsMgr->Start();

	FileSystem::PrepareFolder(app::GetSettings()->general.complete);
	FileSystem::PrepareFolder(app::GetSettings()->general.incomplete);
	FileSystem::PrepareFolder(app::GetSettings()->general.incomplete + "/inf");

	pDownloadTraf->SetShare(app::GetSettings()->net.maxBwIn * 0.95);
	pUploadTraf->SetShare(app::GetSettings()->net.maxBwOut * 0.95);

	pSecurity->Start();
	loadHubs();
	pShareManager->Start();

	if(app::GetSettings()->net.firewalled == Settings::YES)
		logger::bas << "Warning! Incomming connections are restricted. Sharelin will be less effective. See sharelin.conf" << std::endl;
	else pGate_->start();

	pNet->Start();
	pSearchMgr->Start();
	pDiscovery->Start();
	startWebui();
	startTelnet();
	pDownloadManager->Start();
	pHeartbeat_->start();
}

int Director::run()
{
	try { init(); }
	catch(std::exception& e)
	{
		logger::bas << "Couldn't start because of error: " << e.what() << std::endl;
		return 1;
	}
	
	logger::bas << "Running io" << std::endl;

	io_.run();

	return 0;
}

void Director::onTimer(std::time_t n)
{
	now = n;
	pSearchMgr->OnTimer();
	pNet->OnTimer();
	pDownloadManager->OnTimer( now );
	pDownloadTraf->OnTimer(now);
	pUploadTraf->OnTimer(now);
	pShareManager->OnTimer( now );
	pUploadManager->OnTimer( now );
	pUpdates->OnTimer();
	pDiscovery->OnTimer();
}

void Director::shutdown()
{
	io_.post(boost::bind(&Director::stop, this));
}

ba::io_service& Director::io()
{
	return io_;
}

void Director::stop()
{
	logger::bas << "Stopping io" << std::endl;
	io_.stop();

	logger::bas << "Saving settings" << std::endl;
	pSettingsMgr->Save();

	logger::bas << "Aborting async tasks" << std::endl;
	pTaskServer->AbortAll();

	logger::bas << "Shutting down G2 network" << std::endl;
	pNet->Shutdown();

	logger::bas << "Shutting down download manager" << std::endl;
	pDownloadManager->Shutdown();

	logger::bas << "Shutting down upload manager" << std::endl;
	pUploadManager->Shutdown();

	logger::bas << "Shutting down share manager" << std::endl;
	pShareManager->Shutdown();

	pUpdates->Shutdown();
	pDiscovery->Shutdown();

	logger::bas << "Saving hubs list" << std::endl;
	try { pHubCache->Save(app::home() + "/hubs.dat"); }
	catch(std::exception& e)
	{
		logger::bas << "Couldn't save hubs list: " << e.what() << std::endl;
	}

	logger::bas << "Bye!" << std::endl;
}

namespace app
{
	ba::io_service& io() { return pDirector->io(); }
	Settings::Manager* GetSettingsMgr() { return pDirector->pSettingsMgr.get(); }
	const Settings::Storage* GetSettings() { return GetSettingsMgr()->GetStorage(); }
	G2Net* GetNetwork() { return pDirector->pNet.get(); }
	DownloadManager* GetDownloadMgr() { return pDirector->pDownloadManager.get(); }
	HubCache* GetHubCache() { return pDirector->pHubCache.get(); }
	async_task::Server* GetTaskServer() { return pDirector->pTaskServer.get(); }
	TrafManager* GetTraffIn() { return pDirector->pDownloadTraf.get(); }
	TrafManager* GetTraffOut() { return pDirector->pUploadTraf.get(); }
	Share::Manager* GetShareMgr() { return pDirector->pShareManager.get(); }
	FileManager* GetFileMgr() { return pDirector->pFileManager.get(); }
	Search::Manager* GetSearchMgr() { return pDirector->pSearchMgr.get(); }
	UploadManager* GetUploadMgr() { return pDirector->pUploadManager.get(); }
	WebuiServer* GetWebui() { return pDirector->pWebui.get(); }
	TelnetServer* GetTelnet() { return pDirector->pTelnet.get(); }
	History::Keeper* GetHistory() { return pDirector->pHistory.get(); }
	UpdatesWatch* GetUpdatesWatch() { return pDirector->pUpdates.get(); }
	Security* GetSecurity() { return pDirector->pSecurity.get(); }

	void shutdown() { return pDirector->shutdown(); }
	void updateSettings() { pDirector->updateSettings(); }

	Guid guid() { return pDirector->guid(); }
	std::time_t now() { return pDirector->now; }
	std::time_t started() { return pDirector->started; }
	std::time_t since(std::time_t t)
	{
		if(now() < t) throw std::logic_error("Timestamp from the future!");
		return now() - t;
	}

	ip::Endpoint selfEndpoint() { return GetNetwork()->SelfEndpoint(); }
	bool isFirewalled() { return GetNetwork()->IsFirewalled(); }
}

