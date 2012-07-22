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

#include "app.hpp"
#include "application.hpp"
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

Application& inst()
{
	return Application::inst();
}

} // namespace
namespace app
{
	Settings::Manager* settingsMgr() { return inst().pSettingsMgr.get(); }
	const Settings::Storage* settings() { return settingsMgr()->GetStorage(); }
	g2::Network* g2net() { return inst().pNet.get(); }
	UploadManager* uploads() { return inst().pUploadManager.get(); }
	History::Keeper* history() { return inst().pHistory.get(); }
	Security* security() { return inst().pSecurity.get(); }
	Gate* gate() { return inst().pGate.get(); }
	UpdatesWatch* updatesWatch() { return inst().pUpdates.get(); }

	async_task::Server* GetTaskServer() { return inst().pTaskServer.get(); }
	TrafManager* GetTraffIn() { return inst().pDownloadTraf.get(); }
	TrafManager* GetTraffOut() { return inst().pUploadTraf.get(); }
	FileManager* GetFileMgr() { return inst().pFileManager.get(); }
	WebuiServer* GetWebui() { return inst().pWebui.get(); }
	TelnetServer* GetTelnet() { return inst().pTelnet.get(); }

	void debug()	{ inst().debug(); }
	void shutdown() { return inst().shutdown(); }
	void updateSettings() { inst().updateSettings(); }
	void sync_share() { inst().sync_share(); }

	Guid guid() { return inst().guid(); }
	std::time_t started() { return inst().started(); }
	ip::Endpoint endpoint() { return g2net()->selfEndpoint(); }
	bool firewalled() { return g2net()->firewalled(); }
}
