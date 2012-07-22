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

#ifndef APPLICATION_HPP
#define APPLICATION_HPP

#include <ctime>

#include <boost/scoped_ptr.hpp>
#include <boost/noncopyable.hpp>

#include "guid.hpp"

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
class Ticker;
class DownloadMgr;
class ShareMgr;

namespace History 	{ class Keeper; }
namespace Settings 	{ class Manager; }
namespace Settings 	{ class Storage; }
namespace async_task 	{ class Server; }

class Application: public boost::noncopyable
{
public:
	~Application();
	static Application& inst();

	int run();
	void shutdown();
	void debug() const;
	void sync_share();

	Guid guid() const;
	std::time_t started() const { return started_; }
	const Settings::Storage* getSettings() const;

	void updateSettings();

	boost::scoped_ptr <Settings::Manager> pSettingsMgr;
	boost::scoped_ptr <g2::Network> pNet;
	boost::scoped_ptr <UploadManager> pUploadManager;
	boost::scoped_ptr <WebuiServer> pWebui;
	boost::scoped_ptr <TelnetServer> pTelnet;
	boost::scoped_ptr <FileManager> pFileManager;
	boost::scoped_ptr <async_task::Server> pTaskServer;
	boost::scoped_ptr <History::Keeper> pHistory;
	boost::scoped_ptr <Security> pSecurity;
	boost::scoped_ptr <UpdatesWatch> pUpdates;
	std::auto_ptr<Gate> pGate;

	DownloadMgr& downloads();
	ShareMgr& share();
	TrafManager& traf_in();
	TrafManager& traf_out();

private:
	Application();

	void init();
	void startWebui();
	void startTelnet();
	void stop();
	void tick();
	void create_modules();

	Guid guid_;
	std::time_t started_;

	boost::scoped_ptr <Ticker> ticker_;
	boost::scoped_ptr <ShareSync> share_sync_;
	boost::scoped_ptr <DownloadMgr> downloads_;;
	boost::scoped_ptr <ShareMgr> share_;;
	boost::scoped_ptr <TrafManager> traf_in_;
	boost::scoped_ptr <TrafManager> traf_out_;
};

#endif //APPLICATION_HPP

