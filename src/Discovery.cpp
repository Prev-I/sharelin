/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Sharelin Project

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

#include "Discovery.h"
#include "verbose.h"
#include "hubcache.h"
#include "misc.h"
#include "buffer.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <fcntl.h>

extern HubCache hub_cache;

Discovery::Discovery()
{
	running = false;
	last_query = time(0) - 3600;
}
void Discovery::Start()
{
    	// TODO: Load GWC list from external file
	
	if( caches.empty() )
	{
	    LoadDefault();
	}
	
	verb.bas << "We have " << caches.size() << " discovery services" << verb.flush;
}
void Discovery::Query()
{
	if( running )
	{
	    verb.dev << "Discovery::Query() while running!" << verb.flush;
	    return;
	}
	
	if( time(0) - last_query < 15 * 60 )
	{
	    verb.dev << "Tried to get hostfile too early" << verb.flush;
	    return;
	}
	
	verb.dev << "Discovery::Query() starting thread..." << verb.flush;
	
	running = true;
	isUpdate = false;
	
	int r;
	r = pthread_create(&thread, NULL, &Thread, this);
	// TODO: Error handling
}

void* Discovery::Thread(void* p)
{
	((Discovery*)p)->Request();
	((Discovery*)p)->running = false;
	return 0;
}
void Discovery::Request()
{
	// not best solution, but works ;)
	// will be rewritten later
	
	std::string curl;
	std::string req;
	
	// 1. Get a WebCache url
	srand((unsigned)time(0));
	curl = caches[rand() % caches.size()];
	
	URL u;
	if( !ParseURL(curl, &u) )
	{
	    verb.dev << "Bad GWC URL: " << curl << verb.flush;
	    return;
	}
	
	verb.bas << "Querying GWC " << curl << verb.flush;
	
	// The request
	//int sock;
	struct sockaddr_in sv;
	struct hostent *sve;
	
	verb.dev << "Resolving host " << u.sHost << verb.flush;
	
	sve = gethostbyname(u.sHost.c_str());
	if( sve == 0 )
	{
	    verb.dev << "Can't resolve host " << u.sHost.c_str() << verb.flush;
	    return;
	}
	
	int sock;
	sock = socket(AF_INET, SOCK_STREAM, 0);
	if( sock < 0 )
	{
	    verb.dev << "Can't create socket in Discovery::Request(), aborting." << verb.flush;
	    return;
	}
	
	struct timeval tv;
	tv.tv_sec = 30;
	setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,(struct timeval *)&tv,sizeof(struct timeval));
	
	bzero((char*)&sv, sizeof(sv));
	sv.sin_family = AF_INET;
	bcopy((char *)sve->h_addr, (char *)&sv.sin_addr.s_addr, sve->h_length);
	sv.sin_port = htons(u.nPort);
	
	verb.bas << "Connecting to GWC host " << u.sHost << verb.flush;
	
	// quick and dirty connect w/timeout code ;)
	long x;
	fd_set sockset;
	
	if( (x = fcntl(sock, F_GETFL, 0) ) < 0 )
	{
	    verb.bas << "Error connecting to GWC (fcntl) " << u.sHost << " port " << u.nPort << verb.flush;
	    return;
	}
	
	x |= O_NONBLOCK;
	
	if( fcntl(sock, F_SETFL, x) < 0 )
	{
	    verb.bas << "Error connecting to GWC (fcntl2) " << u.sHost << " port " << u.nPort << verb.flush;
	    return;
	}
	
	int y;
	
	if( connect(sock, (sockaddr*)&sv, sizeof(sv)) < 0 )
	{
	    if( errno == EINPROGRESS )
	    {
		do
		{
		    FD_ZERO(&sockset);
		    FD_SET(sock, &sockset);
		    
		    y = select(sock + 1, 0, &sockset, 0, &tv);
		    
		    if( y < 0 && errno == EINTR )
		    {	
			verb.bas << "Error connecting to GWC (select) " << u.sHost << " port " << u.nPort << verb.flush;
			return;
		    }
		    else if( y > 0 )
		    {
			int val;
			socklen_t ss;
			
			ss = sizeof(int);
			if( getsockopt(sock, SOL_SOCKET, SO_ERROR, (void*)(&val), &ss) < 0 || val )
			{
			    verb.bas << "Error connecting to GWC (gso) " << u.sHost << " port " << u.nPort << verb.flush;
			    return;
			}
			
		    }
		    else
		    {
			verb.bas << "Error connecting to GWC (timeout) " << u.sHost << " port " << u.nPort << verb.flush;
			return;
		    }
		    
		    break;
		} while (1);
	    }
	    else
	    {
		verb.bas << "Error connecting to GWC (connect) " << u.sHost << " port " << u.nPort << verb.flush;
		return;
	    }
	}
	
	if( (x = fcntl(sock, F_GETFL, 0) ) < 0 )
	{
	    verb.bas << "Error connecting to GWC (fcntl3) " << u.sHost << " port " << u.nPort << verb.flush;
	    return;
	}
	
	x &= (~O_NONBLOCK);
	
	if( fcntl(sock, F_SETFL, x) < 0 )
	{
	    verb.bas << "Error connecting to GWC (fcntl4) " << u.sHost << " port " << u.nPort << verb.flush;
	    return;
	}
	
	
	
	/*
	if( connect(sock, (sockaddr*)&sv, sizeof(sv)) < 0 )
	{
	    verb.bas << "Error connecting to GWC " << u.sHost << " port " << u.nPort << verb.flush;
	    return;
	}
	*/
	// OK, we're connected, prepare request
	std::string r;
	std::string ur;
	
	if( isUpdate )
	{
	    // updates are not supported, yet
	}
	else
	{
	    ur = u.sURI + "?net=gnutella2&get=1&client=SHLN1.x";
	}
	
	r = "GET " + ur + " HTTP/1.0\r\n";
	r+= "Host: " + u.sHost + "\r\n";
	r+= "User-Agent: Sharelin 1.x\r\n";
	r+= "\r\n";
	
	verb.dev << "Sending GWC request..." << verb.flush;
	
	if( write(sock, r.c_str(), r.length()) < 0 )
	{
	    verb.bas << "dupa!" << verb.flush;
	    return;
	}
	
	verb.dev << "Reading GWC response..." << verb.flush;
	
	Buffer buff;
	char rb[2048];
	int n;
	bzero(&rb, sizeof(rb));
	
	while( (n = read(sock, rb, 2048)) > 0 )
	{
	    buff.Put(std::string(rb));
	    bzero(&rb, sizeof(rb));
	}
	
	close(sock);
	
	std::string sFullResp;
	std::string sHeaders;
	std::string sResponse;
	
	buff.PopString(sFullResp);
	
	n = sFullResp.find("\r\n\r\n", 0);
	if( n < 0 )
	{
	    verb.dev << "Bad HTTP response" << verb.flush;
	    return;
	}
	
	sHeaders = sFullResp.substr(0, n);
	sResponse = sFullResp.substr(n + 1);
	
	if( sHeaders.compare(9, 3, "200") != 0 )
	{
	    verb.dev << "Unknown HTTP status" << verb.flush;
	    return;
	}
	
	boost::replace_all(sResponse, "\r\n", "\n");
	boost::replace_all(sResponse, "\r", "\n");
	boost::replace_all(sResponse, "\n\n", "\n");
	
	// processing GWC response line-by-line
	//std::cout << sResponse << "\n----\n" << std::endl;
	
	std::vector<std::string> lines;
	boost::split(lines, sResponse, boost::is_any_of("\n"));
	std::string sLine;
	std::vector<std::string>::iterator i;
	time_t tx = time(0);
	
	for( i = lines.begin(); i != lines.end(); i++ )
	{
	    sLine = *i;
	    //std::cout << "Line: " << sLine << std::endl;
	    
	    if( sLine.compare(0, 1, "H") == 0 || sLine.compare(0, 1, "h") == 0 )
	    {
		// probably host, let's parse the line
		std::list<std::string> tmp;
		std::string tmp2;
		boost::split(tmp, sLine, boost::is_any_of("|"));
		
		if( tmp.size() < 3 )
		{
		    verb.dev << "Invalid line, skipping" << verb.flush;
		}
		else
		{
		    tmp.pop_front(); // eating 1st segment
		    tmp2 = (std::string)tmp.front();
		    if( !IsIP(tmp2.c_str()) )
		    {
			verb.dev << "Invalid IP, skipping" << verb.flush;
		    }
		    else
		    {
			address4 a(tmp2);
			hub_cache.Add(a, tx);
			last_query = tx;
		    }
		}
	    }
	}
	
	
	verb.bas << "Done GWC" << verb.flush;
}

void Discovery::LoadDefault()
{
	verb.adv << "Loading default discovery services." << verb.flush;
	
	// default hard-coded GWebCaches
	caches.clear();
	caches.push_back("http://grantgalitz.com/Beacon/gwc.php");
	caches.push_back("http://gwc.cluephone.com/skulls.php");
	caches.push_back("http://gwc.frodoslair.net/skulls/skulls");
	caches.push_back("http://gwc.mitigated.net/gwc.php");
	caches.push_back("http://gweb.4octets.co.uk/skulls.php");
	caches.push_back("http://gweb2.4octets.co.uk/gwc.php");
	caches.push_back("http://silvers.servehttp.com/Beacon/gwc.php");
	caches.push_back("http://wc.neoboffins.com/");
	caches.push_back("http://gwc.lame.net/gwcii.php");
	caches.push_back("http://gofoxy.net/gwc/cgi-bin/fc");
	caches.push_back("http://gwc.iblinx.com:2108/gwc/cgi-bin/fc");
	caches.push_back("http://gwc.gofoxy.net:2108/gwc/cgi-bin/fc");
	caches.push_back("http://figgn.net/gwc/");
	caches.push_back("http://cache2.bazookanetworks.com/g2/bazooka.php");
	caches.push_back("http://bbs.robertwoolley.co.uk/GWebCache/skulls.php");
	caches.push_back("http://cache.trillinux.org/g2/bazooka.php");
	caches.push_back("http://dogma.cloud.bishopston.net:33559/");
	caches.push_back("http://gwc2.wodi.org/skulls.php");
	caches.push_back("http://gwc.guufshop.com/skulls/skulls.php");
	caches.push_back("http://karma.cloud.bishopston.net:33559/");

}