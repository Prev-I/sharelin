/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009 Andrey Stroganov <savthe@gmail.com>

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
#include "verbose.hpp"
#include "application.hpp"
#include <boost/asio.hpp>
#include <boost/bind.hpp>
#include "time.hpp"
#include "g2packet.hpp"
#include "debug.hpp"

Verbose verb;
sigset_t signalset;
 
void* SignalHandler(void* p);
void InitSignalHandler(Application* pApp);

void OnTimer(const boost::system::error_code& err, boost::asio::deadline_timer* pTimer, Application* pApp)
{
	if(!err)
	{
		pApp->OnTimer(Time::Now());
		pTimer->expires_from_now(boost::posix_time::milliseconds(100));
		pTimer->async_wait(boost::bind(OnTimer, boost::asio::placeholders::error, pTimer, pApp));
	}
}


/*
void Test()
{
	g2::Packet lni;
	g2::Writer w(lni);

	w.Begin(g2::LNI);

	w.Begin(g2::NA);
	w.Pod(5);
	w.Pod(6);
	w.Close(g2::NA);

	w.Begin(g2::GU);
	w.Pod(7);
	w.Close(g2::GU);
	w.Begin(g2::V);
	w.Pod(8);
	w.Close(g2::V);
	w.Close(g2::LNI);


	Debug::PrintHex(lni.Bytes(), lni.Bytes() + lni.Size());
	std::cout << std::endl;
	g2::Print(lni);
}
*/


int main(int argc, char *argv[])
{
//	Test();
//	return 0;
	std::srand(time(0));
	verb.SetLevel(1);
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

	boost::asio::io_service io;
	Application app(io);

	boost::asio::deadline_timer timer(io, boost::posix_time::milliseconds(10));
	timer.async_wait(boost::bind(OnTimer, boost::asio::placeholders::error, &timer, &app));
	InitSignalHandler(&app);

	app.Run();

	return 0;
}

void* SignalHandler(void* p)
{
	Application* pApp = static_cast<Application*>(p);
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
			pApp->Shutdown();
			break;
		}
	}
	
	return 0;
}
	  
void InitSignalHandler(Application* pApp)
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
	n = pthread_create(&thread, NULL, &SignalHandler, pApp);
	if(n) {
		std::cout << "Can't create signal handling thread" << std::endl;
		exit(n);
	}
}



