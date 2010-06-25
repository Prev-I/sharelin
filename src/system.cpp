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

#include "system.hpp"
#include "g2net.hpp"
#include "downloadmanager.hpp"
#include "searchmanager.hpp"
#include "webuiserver.hpp"
#include "filemanager.hpp"
#include "sharemanager.hpp"
#include "settings.hpp"
#include <string>
#include "identity.hpp"
#include "env.hpp"
#include "io.hpp"
#include "filesystem.hpp"
#include <boost/bind.hpp>
#include "hubcache.hpp"
#include "asynctaskserver.hpp"
#include "uploadmanager.hpp"
#include "traflimit.hpp"
#include <stdexcept>

namespace {
	SystemImpl* pSystem = 0;
}

SystemImpl::SystemImpl(ba::io_service& ioref):
	io(ioref),
	pSettings(new Settings),
	pNet(new G2Net(io)),
	pDownloadManager(new DownloadManager),
	pUploadManager(new UploadManager),
	pSearchMgr(new Search::Manager),
	pWebUI(new WebUIServer(io)),
	pFileManager(new FileManager),
	pShareManager(new share::Manager()),
	pHubCache(new HubCache),
	pTaskServer(new async_task::Server(io)),
	pDownloadTraf(new TrafLimit),
	pUploadTraf(new TrafLimit)
{
	pSystem = this;
}

SystemImpl::~SystemImpl()
{
}

void SystemImpl::VerboseLevel(unsigned int n)
{
	logger.VerboseLevel(n);
}

int SystemImpl::Run()
{
	const std::string myFolder = Env::HomeFolder() + "/.sharelin";
	logger.Open((myFolder + "/sharelin.log").c_str());

	System::LogBas() << "Starting " << Ident::name << std::endl;

	guid.Generate();
	FileSystem::PrepareFolder(myFolder);

	pSettings->Start();

	pDownloadTraf->Max(pSettings->net.maxBwIn * 0.95);
	pUploadTraf->Max(pSettings->net.maxBwOut * 0.95);

	FileSystem::PrepareFolder(pSettings->general.complete);
	FileSystem::PrepareFolder(pSettings->general.incomplete);
	FileSystem::PrepareFolder(pSettings->general.incomplete + "/inf");

	pShareManager->Start();
	pHubCache->Start(pSettings->general.appHome + "/hubs.dat");
	pNet->Start();
	pDownloadManager->Start();
	pWebUI->Start();
	pSearchMgr->Start();
	
	System::LogBas() << "Running io" << std::endl;

	io.run();

	return 0;
}

void SystemImpl::OnTimer(std::time_t n)
{
	now = n;
	pSearchMgr->OnTimer();
	pHubCache->OnTimer();
	pNet->OnTimer();
	pDownloadManager->OnTimer();
	pDownloadTraf->OnTimer(now);
	pUploadTraf->OnTimer(now);
	pShareManager->OnTimer( now );
	pUploadManager->OnTimer( now );
}

void SystemImpl::Shutdown()
{
	io.post(boost::bind(&SystemImpl::Stop, this));
}

void SystemImpl::Stop()
{
	io.stop();
	pDownloadManager->Shutdown();
	pShareManager->Shutdown();
}

namespace System
{
	ba::io_service& GetIo() { return pSystem->io; }
	G2Net* GetG2Network() { return pSystem->pNet.get(); }
	HubCache* GetHubCache() { return pSystem->pHubCache.get(); }
	Settings* GetSettings() { return pSystem->pSettings.get(); }
	async_task::Server* GetTaskServer() { return pSystem->pTaskServer.get(); }
	TrafLimit* GetDownloadTraf() { return pSystem->pDownloadTraf.get(); }
	TrafLimit* GetUploadTraf() { return pSystem->pUploadTraf.get(); }
	share::Manager* GetShareManager() { return pSystem->pShareManager.get(); }
	FileManager* GetFileManager() { return pSystem->pFileManager.get(); }
	Search::Manager* SearchMgr() { return pSystem->pSearchMgr.get(); }
	DownloadManager* GetDownloadManager() { return pSystem->pDownloadManager.get(); }
	UploadManager* GetUploadManager() { return pSystem->pUploadManager.get(); }
	WebUIServer* GetWebUiServer() { return pSystem->pWebUI.get(); }
	Logger& Log() { return pSystem->logger; }
	Logger& LogBas() { return pSystem->logger.Log(0); }
	Logger& LogAdv() { return pSystem->logger.Log(1); }
	Logger& LogDev() { return pSystem->logger.Log(2); }

	void Shutdown() { return pSystem->Shutdown(); }

	GUID Guid() { return pSystem->guid; }
	std::time_t Now() { return pSystem->now; }
	std::time_t Since(std::time_t t)
	{
		const std::time_t now = Now();
		if(now < t) throw std::logic_error("Timestamp from the future!");
		return now - t;
	}

	ip::Endpoint GetEndpoint() { return GetG2Network()->GetEndpoint(); }
	bool Firewalled() { return GetG2Network()->Firewalled(); }

}

