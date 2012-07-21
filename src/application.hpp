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

#include <boost/scoped_ptr.hpp>
#include <boost/noncopyable.hpp>

#include "settings.hpp"
#include "search.hpp"
#include "telnetserver.hpp"
#include "trafmanager.hpp"
#include "filemanager.hpp"
#include "webuiserver.hpp"
#include "dl.hpp"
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

class Application: public boost::noncopyable
{
public:
	~Application();
	static Application& inst();

	int run();
	void shutdown();
	void debug() const;
	void sync_share();
	boost::asio::io_service& io() { return io_; }

	Guid guid() const;
	const Settings::Storage* getSettings() const;

	void updateSettings();

	boost::scoped_ptr <Settings::Manager> pSettingsMgr;
	boost::scoped_ptr <g2::Network> pNet;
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

	std::time_t started;

private:
	Application();

	void init();
	void startWebui();
	void startTelnet();
	void stop();
	void tick();

	boost::asio::io_service io_;

	Guid guid_;
	Ticker ticker_;
	ShareSync share_sync_;
};

#endif //APPLICATION_HPP

