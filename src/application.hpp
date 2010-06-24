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

#ifndef APPLICATION_HPP
#define APPLICATION_HPP
/*
#include "ioforward.hpp"
#include <boost/scoped_ptr.hpp>
#include "traflimit.hpp"
#include <ctime>

class G2Net;
class DownloadManager;
class G2Search;
class WebUIServer;
class FileManager;
class Settings;
class HubCache;
class UploadManager;

namespace async_task { class Server; }
namespace share { class Manager; }
class TrafManager;

class Application
{
public:
	Application(ba::io_service& ioref);
	int Run();
	void Shutdown();
	void OnTimer(std::time_t);
	~Application();

	ba::io_service& io;

	boost::scoped_ptr <Settings> pSettings;
	boost::scoped_ptr <G2Net> pNet;
	boost::scoped_ptr <DownloadManager> pDownloadMan;
	boost::scoped_ptr <UploadManager> pUploadMan;
	boost::scoped_ptr <G2Search> pSearch;
	boost::scoped_ptr <WebUIServer> pWebUI;
	boost::scoped_ptr <FileManager> pFileMan;
	boost::scoped_ptr <share::Manager> pShareMan;
	boost::scoped_ptr <HubCache> pHubCache;
	boost::scoped_ptr <async_task::Server> pTaskServer;

	TrafLimit trafDownload;
	TrafLimit trafUpload;

private:
	void Stop();
};

*/
#endif //APPLICATION_HPP

