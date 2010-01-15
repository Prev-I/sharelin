/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009 Andrey Stroganov <wieldar@gmail.com>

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

#include <signal.h>
#include <iostream>
#include "settings.hpp"
#include "io.hpp"
#include "identity.hpp"
#include "env.hpp"
#include <boost/filesystem.hpp>
#include "uiport.hpp"
#include "verbose.hpp"
#include "webuiserver.hpp"
#include "g2net.hpp"


Settings settings;
Verbose verb;

int Run();
void PrepareFolder(const std::string& folder);
	
sigset_t signalset;

void* SignalHandler(void* p)
{
	ba::io_service& io = *static_cast<ba::io_service*>(p);
	sigset_t set;
	sigemptyset(&set);
	sigaddset(&set, SIGPIPE);
	sigaddset(&set, SIGINT);
	
	pthread_sigmask(SIG_UNBLOCK, &set, NULL);
	
	verb.adv << "Thread " << pthread_self() << ": SignalHandler" << verb.flush;
	
	for (;;) 
	{
		int sig;
		if(sigwait(&set, &sig)) 
			std::cout << "Error in sigwait()" << std::endl;
		
		if(sig == SIGINT) {
			std::cout << "Got SIGINT. Shutting down" << std::endl;
			io.stop();
			break;
		}
	}
	
	return 0;
}
	  
void InitSignalHandler(ba::io_service& io)
{
	sigemptyset(&signalset);
	sigaddset(&signalset, SIGPIPE);
	sigaddset(&signalset, SIGINT);
	
	int n;
	n = pthread_sigmask(SIG_BLOCK, &signalset, NULL);
	if(n) {
		std::cout << "Error in pthread_sigmask()" << std::endl;
		exit(n);
	}
	
	pthread_t thread;
	n = pthread_create(&thread, NULL, &SignalHandler, &io);
	if(n) {
		std::cout << "Can't create signal handling thread" << std::endl;
		exit(n);
	}
}


int main(int argc, char *argv[])
{
	std::srand(time(0));
	verb.SetLevel(2);
	bool daemon = false;
	for (int i = 1; i < argc; ++i) {
		if( strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0 ) {
			std::cout << "List of options:" << std::endl;
			std::cout << "-h, --help           This help list" << std::endl;
			std::cout << "-d, --daemon         Daemon mode (work in background)" << std::endl;
			std::cout << "-v n, --verbose n    Set verbose level to n" << std::endl;
			return 0;
			
		}
		if( strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--daemon") == 0 ) {
			daemon = true;
			verb.SetLevel(0);
		}
		if( strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0 ) {
			if( i == argc - 1 ) {
				std::cout << "Use -v n, where n -- verbose level";
				return 1;
			}
			verb.SetLevel(atoi(argv[++i]));
		}
	}

	if(daemon)
		if(fork()>0) return 0;

	return Run();
}

int Run()
{
	const std::string myFolder = Env::HomeFolder() + "/.sharelin";
	PrepareFolder(myFolder);
	verb.Open(myFolder + "/sharelin.log");

	verb.adv << "Creating io" << verb.flush;
	ba::io_service io;

	verb.adv << "Starting signal handler" << verb.flush;
	InitSignalHandler(io);

	verb.adv << "Loading settings" << verb.flush;
	settings.Init();
	PrepareFolder(settings.general.complete);
	PrepareFolder(settings.general.incomplete);

	verb.adv << "Starting G2 net" << verb.flush;
	ba::ip::tcp::endpoint netEndpoint(ba::ip::tcp::v4(), settings.net.listenPort);
	G2Net g2net(io, netEndpoint);

	verb.adv << "Starting WebUI" << verb.flush;
	ba::ip::tcp::endpoint webUIEndpoint(ba::ip::tcp::v4(), settings.webui.port);

	UIPort uiport(g2net);

	WebUIServer webui(io, webUIEndpoint, uiport);

	verb.adv << "Running io" << verb.flush;
	io.run();
	verb.bas << "Shutting down" << verb.flush;

	return 0;
}

void PrepareFolder(const std::string& folder)
{
	using namespace boost::filesystem;
	path p(folder);
	if(!exists(p))
	{
		verb.bas << "Folder " << folder << " doesn't exist. Creating." << verb.flush;
		create_directory(p);
	}
}

