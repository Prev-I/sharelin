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

#include "application.hpp"
#include "g2net.hpp"
#include "downloadmanager.hpp"
#include "g2search.hpp"
#include "webuiserver.hpp"
#include "filemanager.hpp"
#include "sharemanager.hpp"
#include "settings.hpp"
#include <string>
#include "identity.hpp"
#include "verbose.hpp"
#include "env.hpp"
#include "io.hpp"
#include "filesystem.hpp"
#include <boost/bind.hpp>
#include "hubcache.hpp"
#include "asynctaskserver.hpp"
#include "trafmanager.hpp"

void PrepareFolder(const std::string& path);

Application::Application(ba::io_service& ioref):
	io(ioref),
	pSettings(new Settings),
	pNet(new G2Net(*this)),
	pDownloadMan(new DownloadManager(*this)),
	pSearch(new G2Search(*this)),
	pWebUI(new WebUIServer(*this)),
	pFileMan(new FileManager),
	pShareMan(new ShareManager(*this)),
	pHubCache(new HubCache),
	pTaskServer(new AsyncTaskServer(*this)),
	pTrafMan(new TrafManager)
{
}

int Application::Run()
{
	const std::string myFolder = Env::HomeFolder() + "/.sharelin";
	PrepareFolder(myFolder);

	verb.Open(myFolder + "/sharelin.log");

	verb.bas << "Starting " << Ident::name << "..." << verb.flush; 

	pSettings->Start();

	PrepareFolder(pSettings->general.complete);
	PrepareFolder(pSettings->general.incomplete);
	PrepareFolder(pSettings->general.incomplete + "/inf");

	pTrafMan->MaxIn(pSettings->net.maxBwIn);
	pTrafMan->MaxOut(pSettings->net.maxBwOut);
	pShareMan->Start();
	pHubCache->Start(pSettings->general.appHome + "/hubs.dat");
	pNet->Start();
	pDownloadMan->Start();
	pWebUI->Start();
	pSearch->Start();
	
	verb.bas << "Running io" << verb.flush;
	io.run();

	return 0;
}

void Application::OnTimer()
{
	pSearch->OnTimer();
	pHubCache->OnTimer();
	pNet->OnTimer();
	pTrafMan->OnTimer();
	pDownloadMan->OnTimer();
	//pTaskServer->OnTimer();
}

void Application::Shutdown()
{
	io.post(boost::bind(&Application::Stop, this));
}

Application::~Application()
{
}

void Application::Stop()
{
	io.stop();
	pDownloadMan->Shutdown();
	pShareMan->Shutdown();
}

void PrepareFolder(const std::string& path)
{
	if(!FileSystem::Exists(path))
	{
		verb.bas << "Folder " << path << " doesn't exist. Creating." << verb.flush;
		FileSystem::CreateDirectory(path);
	}
}

