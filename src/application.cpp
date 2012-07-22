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

#include <boost/bind.hpp>

#include "application.hpp"
#include "verb.hpp"
#include "filesystem.hpp"
#include "appdefs.hpp"
#include "util.hpp"
#include "downloads.hpp"
#include "io.hpp"
#include "settings.hpp"
#include "search.hpp"
#include "telnetserver.hpp"
#include "trafmanager.hpp"
#include "filemanager.hpp"
#include "webuiserver.hpp"
#include "g2net.hpp"
#include "share.hpp"
#include "asynctaskserver.hpp"
#include "uploadmanager.hpp"
#include "history.hpp"
#include "security.hpp"
#include "share_sync.hpp"
#include "gate.hpp"
#include "updateswatch.hpp"
#include "ticker.hpp"

namespace {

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

using namespace boost;

Application& Application::inst()
{
	static Application a;
	return a;
}

Application::Application()
{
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
	traf_in_->quota(getSettings()->net.maxBwIn * 0.95);
	traf_out_->quota(getSettings()->net.maxBwOut * 0.95);
	pWebui->UpdateSettings();
	share_->updateSettings();
}

void Application::startWebui()
{
	const uint port = getSettings()->webui.port;
	if(port == 0) return;

	verb1::app << "Starting web ui on port " << port << std::endl;
	pWebui->Start();
	//pWebui->GetPrefs().sorting.Update(Ui::Tags::sres, Ui::Tags::sources);
}

void Application::startTelnet()
{
	const uint port = getSettings()->telnet.port;
	if(port == 0) return;

	verb1::app << "Starting telnet on port " << port << std::endl;
	pTelnet->Start();
	//pTelnet->GetPrefs().sorting.Update(Ui::Tags::sres, Ui::Tags::sources);
}

void Application::debug() const
{
	SearchMan::inst().debug();
	pWebui->debug();
	pGate->debug();
	pNet->debug();
	pUploadManager->debug();

}

void Application::create_modules()
{
	pSettingsMgr.reset(new Settings::Manager);
	pNet.reset(new g2::Network);
	pUploadManager.reset(new UploadManager);
	pWebui.reset(new WebuiServer(app::io()));
	pTelnet.reset(new TelnetServer(app::io()));
	pFileManager.reset(new FileManager);
	pTaskServer.reset(new async_task::Server(app::io(), 5));
	pHistory.reset(new History::Keeper);
	pSecurity.reset(new Security);
	pUpdates.reset(new UpdatesWatch(app::io()));
	pGate.reset(new Gate);

	ticker_.reset(new Ticker(app::io()));
	share_sync_.reset(new ShareSync);
	downloads_.reset(new DownloadMgr);
	share_.reset(new ShareMgr);
	traf_in_.reset(new TrafManager);
	traf_out_.reset(new TrafManager);
}

void Application::init()
{
	verb1::app << "Starting " << app::name << std::endl;

	started_ = std::time(0);
	guid_.generate();

	create_modules();

	pSettingsMgr->Start();

	FileSystem::PrepareFolder(getSettings()->general.complete);
	FileSystem::PrepareFolder(getSettings()->general.incomplete);
	FileSystem::PrepareFolder(getSettings()->general.incomplete + "/inf");

	traf_in_->quota(getSettings()->net.maxBwIn * 0.95);
	traf_out_->quota(getSettings()->net.maxBwOut * 0.95);

	pSecurity->Start();
	share_->start();

	if(getSettings()->net.firewalled == Settings::YES)
		verb1::app << "Warning! Incomming connections are restricted. Sharelin will be less effective. See sharelin.conf" << std::endl;
	else pGate->start();

	pNet->start();
	startWebui();
	startTelnet();
	downloads_->Start();
	share_sync_->start();

	ticker_->tick(posix_time::milliseconds(100), bind(&Application::tick, this));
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

	app::io().run();

	verb1::app << "Bye!" << std::endl;

	return 0;
}

void Application::tick()
{
	const std::time_t now = util::now();

	SearchMan::inst().tick();
	pNet->tick();
	traf_in_->tick(now);
	traf_out_->tick(now);
	share_->tick();
	pUploadManager->OnTimer( now );
	pUpdates->OnTimer();

	ticker_->tick(posix_time::milliseconds(100), bind(&Application::tick, this));
}

void Application::shutdown()
{
	app::io().post(boost::bind(&Application::stop, this));
}

DownloadMgr& Application::downloads() { return *downloads_; }
ShareMgr& Application::share() { return *share_; }
TrafManager& Application::traf_in() { return *traf_in_; }
TrafManager& Application::traf_out() { return *traf_out_; }

void Application::stop()
{
	verb1::app << "Shutting down" << std::endl;

	ticker_->cancel();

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
	pNet->shutdown();

	verb1::app << "Shutting down download manager" << std::endl;
	downloads_->Shutdown();

	verb1::app << "Shutting down upload manager" << std::endl;
	pUploadManager->Shutdown();

	verb1::app << "Shutting down share manager" << std::endl;
	share_->shutdown();
	share_sync_->stop();

	pUpdates->Shutdown();

}

void Application::sync_share()
{
	share_sync_->sync();
}

