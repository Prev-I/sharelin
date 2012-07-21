/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009-2011  Andrey Stroganov <savthe@gmail.com>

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

#ifndef APP_HPP
#define APP_HPP

#include <ctime>

#include "ip.hpp"
#include "guid.hpp"
#include "settings/storage.hpp"

class Gate;
namespace g2 { class Network; }
class Security;
class TrafLimit;
class Heartbeat;
class WebuiServer;
class FileManager;
class TrafManager;
class ShareManager;
class UpdatesWatch;
class TelnetServer;
class UploadManager;
class ShareSync;

namespace History 	{ class Keeper; }
namespace Settings 	{ class Manager; }
namespace async_task 	{ class Server; }

namespace app 
{
	const Settings::Storage* settings();
	Settings::Manager* settingsMgr();
	g2::Network* g2net();
	UploadManager* uploads();
	Security* security();
	Gate* gate();
	UpdatesWatch* updatesWatch();
	History::Keeper* history();
	async_task::Server* GetTaskServer();
	TrafManager* GetTraffIn();
	TrafManager* GetTraffOut();
	FileManager* GetFileMgr();
	WebuiServer* GetWebui();
	TelnetServer* GetTelnet();

	void debug();
	void shutdown();
	void updateSettings();
	void sync_share();
	std::time_t started();
	Guid guid();
	ip::Endpoint endpoint();
	bool firewalled();

} //namespace app

#endif //APP_HPP

