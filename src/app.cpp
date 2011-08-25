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

#include "app.hpp"
#include "g2net.hpp"
#include "downloadmanager.hpp"
#include "search/manager.hpp"
#include "webuiserver.hpp"
#include "filemanager.hpp"
#include "share.hpp"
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
#include "gate.hpp"
#include "heartbeat.hpp"
#include "gate.hpp"
#include "verb.hpp"

namespace {
Application* pApplication = 0;

const std::time_t HANDLE_LOG_PERIOD = 60;

template <typename T>
void startService(T& s, const std::string& name)
{
	verb1::app << "Starting " << name << std::endl;
	try
	{
		s->start();
	}
	catch(std::exception& e)
	{
		verb1::app << "Couldn't start " << name << " because of error: " << e.what() << std::endl;
		throw;
	}
}

} //namespace

Application::Application(ba::io_service& ioref):
	io(ioref)
{
	pApplication = this;
}

Application::~Application()
{
}

Guid Application::guid() const 
{
	return guid_;
}

const Settings::Storage* Application::getSettings() const
{ 
	return pSettingsMgr->GetStorage(); 
}

void Application::updateSettings()
{
	pSettingsMgr->Save();
	pDownloadTraf->SetShare(app::settings()->net.maxBwIn * 0.95);
	pUploadTraf->SetShare(app::settings()->net.maxBwOut * 0.95);
	pWebui->UpdateSettings();
	pShare->updateSettings();
}

void Application::startWebui()
{
	const uint port = app::settings()->webui.port;
	if(port == 0) return;

	verb1::app << "Starting web ui on port " << port << std::endl;
	pWebui->Start();
	//pWebui->GetPrefs().sorting.Update(Ui::Tags::sres, Ui::Tags::sources);
}

void Application::startTelnet()
{
	const uint port = app::settings()->telnet.port;
	if(port == 0) return;

	verb1::app << "Starting telnet on port " << port << std::endl;
	pTelnet->Start();
	//pTelnet->GetPrefs().sorting.Update(Ui::Tags::sres, Ui::Tags::sources);
}

void Application::loadHubs()
{
	const std::string hubsFile = app::home() + "/hubs.dat";

	if(!FileSystem::Exists(hubsFile)) return;

	verb1::app << "Loading hubs list" << std::endl;
	try 
	{ 
		pHubCache->Load(app::home() + "/hubs.dat"); 
		verb1::app << "Hub cache size: " << pHubCache->Size() << std::endl;
	}
	catch (std::exception& e)
	{
		verb1::app << "Couldn't load hubs list: " << e.what() << std::endl;
	}
}

void Application::debug() const
{
	pSearchMgr->debug();
	pWebui->debug();
}

void Application::init()
{
	pHeartbeat_.reset(new Heartbeat(this, 100));
	pSettingsMgr.reset(new Settings::Manager);
	pNet.reset(new G2Net);
	pDownloadManager.reset(new DownloadManager);
	pUploadManager.reset(new UploadManager);
	pSearchMgr.reset(new srch::Manager);
	pWebui.reset(new WebuiServer(io));
	pTelnet.reset(new TelnetServer(io));
	pFileManager.reset(new FileManager);
	pShare.reset(new share::Interface);
	pHubCache.reset(new HubCache(10000));
	pTaskServer.reset(new async_task::Server(io, 5));
	pDownloadTraf.reset(new TrafManager);
	pUploadTraf.reset(new TrafManager);
	pHistory.reset(new History::Keeper);
	pSecurity.reset(new Security);
	pUpdates.reset(new UpdatesWatch(io));
	pDiscovery.reset(new Discovery(io));
	pGate.reset(new Gate);

	started = std::time(0);
	guid_.generate();

	verb1::app << "Starting " << app::name << std::endl;

	pSettingsMgr->Start();

	FileSystem::PrepareFolder(app::settings()->general.complete);
	FileSystem::PrepareFolder(app::settings()->general.incomplete);
	FileSystem::PrepareFolder(app::settings()->general.incomplete + "/inf");

	pDownloadTraf->SetShare(app::settings()->net.maxBwIn * 0.95);
	pUploadTraf->SetShare(app::settings()->net.maxBwOut * 0.95);

	pSecurity->Start();
	loadHubs();
	pShare->start();

	if(app::settings()->net.firewalled == Settings::YES)
		verb1::app << "Warning! Incomming connections are restricted. Sharelin will be less effective. See sharelin.conf" << std::endl;
	else pGate->start();

	pNet->Start();
	pDiscovery->Start();
	startWebui();
	startTelnet();
	pDownloadManager->Start();
	pHeartbeat_->start();
}

int Application::run()
{
	try { init(); }
	catch(std::exception& e)
	{
		verb1::app << "Couldn't start because of error: " << e.what() << std::endl;
		return 1;
	}
	
	verb1::app << "Running io" << std::endl;

	io.run();

	verb1::app << "Bye!" << std::endl;

	return 0;
}

void Application::tick(std::time_t n)
{
	now = n;
	pSearchMgr->tick();
	pNet->OnTimer();
	pDownloadManager->OnTimer( now );
	pDownloadTraf->OnTimer(now);
	pUploadTraf->OnTimer(now);
	pShare->tick();
	pUploadManager->OnTimer( now );
	pUpdates->OnTimer();
	pDiscovery->OnTimer();
}

void Application::shutdown()
{
	io.post(boost::bind(&Application::stop, this));
}

void Application::stop()
{
	verb1::app << "Shutting down" << std::endl;

	pHeartbeat_->cancel();

	verb1::app << "Shutting down connections acceptor" << std::endl;
	pGate->shutdown();

	verb1::app << "Saving settings" << std::endl;
	pSettingsMgr->Save();

	verb1::app << "Aborting async tasks" << std::endl;
	pTaskServer->AbortAll();

	verb1::app << "Shutting down web ui server" << std::endl;
	pWebui->stop();

	verb1::app << "Shutting down telnet server" << std::endl;
	pTelnet->stop();

	verb1::app << "Shutting down G2 network" << std::endl;
	pNet->Shutdown();

	verb1::app << "Shutting down download manager" << std::endl;
	pDownloadManager->Shutdown();

	verb1::app << "Shutting down upload manager" << std::endl;
	pUploadManager->Shutdown();

	verb1::app << "Shutting down share manager" << std::endl;
	pShare->shutdown();

	pUpdates->Shutdown();
	pDiscovery->Shutdown();

	verb1::app << "Saving hubs list" << std::endl;
	try { pHubCache->Save(app::home() + "/hubs.dat"); }
	catch(std::exception& e)
	{
		verb1::app << "Couldn't save hubs list: " << e.what() << std::endl;
	}
}

namespace app
{
	ba::io_service& io() { return pApplication->io; }
	Settings::Manager* settingsMgr() { return pApplication->pSettingsMgr.get(); }
	const Settings::Storage* settings() { return settingsMgr()->GetStorage(); }
	G2Net* g2net() { return pApplication->pNet.get(); }
	DownloadManager* downloads() { return pApplication->pDownloadManager.get(); }
	UploadManager* uploads() { return pApplication->pUploadManager.get(); }
	share::Interface* getShare() { return pApplication->pShare.get(); }
	srch::Manager* searches() { return pApplication->pSearchMgr.get(); }
	History::Keeper* history() { return pApplication->pHistory.get(); }
	Security* security() { return pApplication->pSecurity.get(); }
	Gate* gate() { return pApplication->pGate.get(); }
	UpdatesWatch* updatesWatch() { return pApplication->pUpdates.get(); }

	HubCache* GetHubCache() { return pApplication->pHubCache.get(); }
	async_task::Server* GetTaskServer() { return pApplication->pTaskServer.get(); }
	TrafManager* GetTraffIn() { return pApplication->pDownloadTraf.get(); }
	TrafManager* GetTraffOut() { return pApplication->pUploadTraf.get(); }
	FileManager* GetFileMgr() { return pApplication->pFileManager.get(); }
	WebuiServer* GetWebui() { return pApplication->pWebui.get(); }
	TelnetServer* GetTelnet() { return pApplication->pTelnet.get(); }

	void debug()	{ pApplication->debug(); }
	void shutdown() { return pApplication->shutdown(); }
	void updateSettings() { pApplication->updateSettings(); }

	Guid guid() { return pApplication->guid(); }
	std::time_t now() { return pApplication->now; }
	std::time_t started() { return pApplication->started; }
	std::time_t since(std::time_t t)
	{
		if(now() < t) throw std::logic_error("Timestamp from the future!");
		return now() - t;
	}

	ip::Endpoint endpoint() { return g2net()->selfEndpoint(); }
	bool firewalled() { return g2net()->firewalled(); }
}

