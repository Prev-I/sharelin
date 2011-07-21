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

#include "system.hpp"
#include "g2net.hpp"
#include "downloadmanager.hpp"
#include "searchmanager.hpp"
#include "webuiserver.hpp"
#include "filemanager.hpp"
#include "sharemanager.hpp"
#include "settings.hpp"
#include "app.hpp"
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

namespace {
	SystemImpl* pSystem = 0;

	const std::time_t HANDLE_LOG_PERIOD = 60;
}

SystemImpl::SystemImpl(ba::io_service& ioref):
	io(ioref),
	pSettingsMgr(new Settings::Manager),
	pNet(new G2Net(io)),
	pDownloadManager(new DownloadManager),
	pUploadManager(new UploadManager),
	pSearchMgr(new Search::Manager),
	pWebui(new WebuiServer(io)),
	pTelnet(new TelnetServer(io)),
	pFileManager(new FileManager),
	pShareManager(new Share::Manager()),
	pHubCache(new HubCache(10000)),
	pTaskServer(new async_task::Server(io, 5)),
	pDownloadTraf(new TrafManager),
	pUploadTraf(new TrafManager),
	pHistory(new History::Keeper),
	pSecurity(new Security),
	pUpdates(new UpdatesWatch(io)),
	pDiscovery(new Discovery(io)),
	pGate(new Gate(io))
{
	pSystem = this;
}

SystemImpl::~SystemImpl()
{
}

void SystemImpl::UpdateSettings()
{
	pSettingsMgr->Save();
	pDownloadTraf->SetShare(System::GetSettings()->net.maxBwIn * 0.95);
	pUploadTraf->SetShare(System::GetSettings()->net.maxBwOut * 0.95);
	pWebui->UpdateSettings();
}

void SystemImpl::StartWebui()
{
	const uint port = System::GetSettings()->webui.port;
	if(port == 0) return;

	logger::bas << "Starting web ui on port " << port << std::endl;
	pWebui->Start();
	//pWebui->GetPrefs().sorting.Update(Ui::Tags::sres, Ui::Tags::sources);
}

void SystemImpl::StartTelnet()
{
	const uint port = System::GetSettings()->telnet.port;
	if(port == 0) return;

	logger::bas << "Starting telnet on port " << port << std::endl;
	pTelnet->Start();
	//pTelnet->GetPrefs().sorting.Update(Ui::Tags::sres, Ui::Tags::sources);
}

/*
void SystemImpl::LoadSettings()
{
	logger::bas << "Loading settings" << std::endl;
	pSettings->Init(home);
	if(FileSystem::Exists(confFile))
	{
		try{ pSettings->Load(confFile); }
		catch(std::exception& e)
		{
			logger::bas << "Couldn't load settings: " << e.what() << std::endl;
		}
	}
	else 
		logger::bas << "Config (" << confFile << ") not found. Default settings loaded" << std::endl;
}
*/

void SystemImpl::LoadHubs()
{
	const std::string hubsFile = App::Home() + "/hubs.dat";

	if(!FileSystem::Exists(hubsFile)) return;

	logger::bas << "Loading hubs list" << std::endl;
	try 
	{ 
		pHubCache->Load(App::Home() + "/hubs.dat"); 
		logger::bas << "Hub cache size: " << pHubCache->Size() << std::endl;
	}
	catch (std::exception& e)
	{
		logger::bas << "Couldn't load hubs list: " << e.what() << std::endl;
	}
}

void SystemImpl::Init()
{
	started = std::time(0);
	guid.Generate();

	logger::bas << "Starting " << App::name << std::endl;

	pSettingsMgr->Start();

	FileSystem::PrepareFolder(System::GetSettings()->general.complete);
	FileSystem::PrepareFolder(System::GetSettings()->general.incomplete);
	FileSystem::PrepareFolder(System::GetSettings()->general.incomplete + "/inf");

	pDownloadTraf->SetShare(System::GetSettings()->net.maxBwIn * 0.95);
	pUploadTraf->SetShare(System::GetSettings()->net.maxBwOut * 0.95);

	pSecurity->Start();
	LoadHubs();
	pShareManager->Start();

	if(System::GetSettings()->net.firewalled == Settings::YES)
		logger::bas << "Warning! Incomming connections are restricted. Sharelin will be less effective. See sharelin.conf" << std::endl;
	else pGate->Start(System::GetSettings()->net.listenPort);

	pNet->Start();
	pSearchMgr->Start();
	pDiscovery->Start();
	StartWebui();
	StartTelnet();
	pDownloadManager->Start();
}

int SystemImpl::Run()
{
	try { Init(); }
	catch(std::exception& e)
	{
		logger::bas << "Couldn't start because of error: " << e.what() << std::endl;
		return 1;
	}
	
	logger::bas << "Running io" << std::endl;

	io.run();

	return 0;
}

void SystemImpl::OnTimer(std::time_t n)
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

void SystemImpl::Shutdown()
{
	io.post(boost::bind(&SystemImpl::Stop, this));
}

void SystemImpl::Stop()
{
	logger::bas << "Stopping io" << std::endl;
	io.stop();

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
	try { pHubCache->Save(App::Home() + "/hubs.dat"); }
	catch(std::exception& e)
	{
		logger::bas << "Couldn't save hubs list: " << e.what() << std::endl;
	}

	logger::bas << "Bye!" << std::endl;
}

namespace System
{
	ba::io_service& GetIo() { return pSystem->io; }
	Settings::Manager* GetSettingsMgr() { return pSystem->pSettingsMgr.get(); }
	const Settings::Storage* GetSettings() { return GetSettingsMgr()->GetStorage(); }
	G2Net* GetNetwork() { return pSystem->pNet.get(); }
	DownloadManager* GetDownloadMgr() { return pSystem->pDownloadManager.get(); }
	HubCache* GetHubCache() { return pSystem->pHubCache.get(); }
	async_task::Server* GetTaskServer() { return pSystem->pTaskServer.get(); }
	TrafManager* GetTraffIn() { return pSystem->pDownloadTraf.get(); }
	TrafManager* GetTraffOut() { return pSystem->pUploadTraf.get(); }
	Share::Manager* GetShareMgr() { return pSystem->pShareManager.get(); }
	FileManager* GetFileMgr() { return pSystem->pFileManager.get(); }
	Search::Manager* GetSearchMgr() { return pSystem->pSearchMgr.get(); }
	UploadManager* GetUploadMgr() { return pSystem->pUploadManager.get(); }
	WebuiServer* GetWebui() { return pSystem->pWebui.get(); }
	TelnetServer* GetTelnet() { return pSystem->pTelnet.get(); }
	History::Keeper* GetHistory() { return pSystem->pHistory.get(); }
	UpdatesWatch* GetUpdatesWatch() { return pSystem->pUpdates.get(); }
	Security* GetSecurity() { return pSystem->pSecurity.get(); }
	Gate* gate() { return pSystem->pGate.get(); }

	void Shutdown() { return pSystem->Shutdown(); }
	void UpdateSettings() { pSystem->UpdateSettings(); }

	GUID Guid() { return pSystem->guid; }
	std::time_t Now() { return pSystem->now; }
	std::time_t Started() { return pSystem->started; }
	std::time_t Since(std::time_t t)
	{
		const std::time_t now = Now();
		if(now < t) throw std::logic_error("Timestamp from the future!");
		return now - t;
	}

	Ip::Endpoint SelfEndpoint() { return GetNetwork()->SelfEndpoint(); }
	bool IsFirewalled() { return GetNetwork()->IsFirewalled(); }

}

