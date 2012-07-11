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
#include <memory>

#include <boost/shared_ptr.hpp>
#include <boost/scoped_ptr.hpp>
#include <boost/noncopyable.hpp>

#include "io.hpp"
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
namespace dl { class DownloadManager; }

namespace History 	{ class Keeper; }
namespace Settings 	{ class Manager; }
namespace async_task 	{ class Server; }


class Application: public boost::noncopyable
{
public:
	Application(ba::io_service&);
	~Application();

	ba::io_service& io;

	int run();
	void shutdown();
	void tick(std::time_t);
	void debug() const;

	Guid guid() const;
	const Settings::Storage* getSettings() const;

	void updateSettings();

	boost::scoped_ptr <Settings::Manager> pSettingsMgr;
	boost::scoped_ptr <g2::Network> pNet;
	boost::scoped_ptr <dl::DownloadManager> pDownloadManager;
	boost::scoped_ptr <UploadManager> pUploadManager;
	boost::scoped_ptr <WebuiServer> pWebui;
	boost::scoped_ptr <TelnetServer> pTelnet;
	boost::scoped_ptr <FileManager> pFileManager;
	boost::scoped_ptr <async_task::Server> pTaskServer;
	boost::scoped_ptr <TrafManager> pDownloadTraf;
	boost::scoped_ptr <TrafManager> pUploadTraf;
	boost::scoped_ptr <History::Keeper> pHistory;
	boost::scoped_ptr <Security> pSecurity;
	boost::scoped_ptr <UpdatesWatch> pUpdates;
	std::auto_ptr<Gate> pGate;


	std::time_t now;
	std::time_t started;


private:
	void init();
	void startWebui();
	void startTelnet();
	void stop();

	std::auto_ptr<Heartbeat> pHeartbeat_;

	Guid guid_;
};

namespace app 
{
	ba::io_service& io();
	const Settings::Storage* settings();
	Settings::Manager* settingsMgr();
	g2::Network* g2net();
	dl::DownloadManager* downloads();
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
	std::time_t now();
	std::time_t started();
	std::time_t since(std::time_t);
	Guid guid();
	ip::Endpoint endpoint();
	bool firewalled();
} //namespace app

#endif //APP_HPP

