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

namespace {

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

Director::Director(ba::io_service& ioref):
	io_(ioref),
	pSettingsMgr(new Settings::Manager),
	pNet(new G2Net(io_)),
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
	pGate(new Gate(io_))
{
}

ba::io_service& Director::io()
{
	return io_;
}

std::time_t Director::since(std::time_t t)
{
	if(now_ < t) throw std::logic_error("Timestamp from the future!");
	return now_ - t;
}

const Settings::Storage* Director::GetSettings()
{
	return pSettingsMgr->GetStorage();
}

Director::~Director()
{
}

void Director::updateSettings()
{
	pSettingsMgr->Save();
	pDownloadTraf->SetShare(GetSettings()->net.maxBwIn * 0.95);
	pUploadTraf->SetShare(GetSettings()->net.maxBwOut * 0.95);
	pWebui->UpdateSettings();
}

void Director::startWebui()
{
	const uint port = GetSettings()->webui.port;
	if(port == 0) return;

	logger::bas << "Starting web ui on port " << port << std::endl;
	pWebui->Start();
	//pWebui->GetPrefs().sorting.Update(Ui::Tags::sres, Ui::Tags::sources);
}

void Director::startTelnet()
{
	const uint port = GetSettings()->telnet.port;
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
	started_ = std::time(0);
	guid_.Generate();

	logger::bas << "Starting " << app::name << std::endl;

	pSettingsMgr->Start();

	FileSystem::PrepareFolder(GetSettings()->general.complete);
	FileSystem::PrepareFolder(GetSettings()->general.incomplete);
	FileSystem::PrepareFolder(GetSettings()->general.incomplete + "/inf");

	pDownloadTraf->SetShare(GetSettings()->net.maxBwIn * 0.95);
	pUploadTraf->SetShare(GetSettings()->net.maxBwOut * 0.95);

	pSecurity->Start();
	loadHubs();
	pShareManager->Start();

	if(GetSettings()->net.firewalled == Settings::YES)
		logger::bas << "Warning! Incomming connections are restricted. Sharelin will be less effective. See sharelin.conf" << std::endl;
	else pGate->Start(GetSettings()->net.listenPort);

	pNet->Start();
	pSearchMgr->Start();
	pDiscovery->Start();
	startWebui();
	startTelnet();
	pDownloadManager->Start();
}

GUID Director::guid() { return guid_; }
std::time_t Director::now() { return now_; }
std::time_t Director::started() { return started_; }

Ip::Endpoint Director::selfEndpoint() { return pNet->SelfEndpoint(); }
bool Director::isFirewalled() { return pNet->IsFirewalled(); }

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
	now_ = n;
	pSearchMgr->OnTimer();
	pNet->OnTimer();
	pDownloadManager->OnTimer( now_ );
	pDownloadTraf->OnTimer(now_);
	pUploadTraf->OnTimer(now_);
	pShareManager->OnTimer( now_ );
	pUploadManager->OnTimer( now_ );
	pUpdates->OnTimer();
	pDiscovery->OnTimer();
}

void Director::shutdown()
{
	io_.post(boost::bind(&Director::stop, this));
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

