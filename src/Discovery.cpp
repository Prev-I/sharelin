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
#include <sys/types.h>
#include <netdb.h>
#include <fcntl.h>
#include <fstream>

extern HubCache hub_cache;

GWebCache::GWebCache(const std::string& u, time_t lastq, GWCStatus st)
{
    url = u;
    last_query = lastq;
    status = st;
}
bool GWebCache::CanQuery(time_t t)
{
    if( t == 0 )
	t = time(0);
    
    return (t - last_query > 3600); // GWC should be queried no more than once per hour
}

Discovery::Discovery()
{
    running = false;
    pRequest = 0;
    last_query = 0;
}
Discovery::~Discovery()
{
    std::vector<GWebCache*>::iterator i;
    for( i = caches.begin(); i != caches.end(); )
    {
	delete (*i);
	i = caches.erase(i);
    }
    
    for( i = banned_caches.begin(); i != banned_caches.end(); )
    {
	delete (*i);
	i = banned_caches.erase(i);
    }
    
    if( pRequest )
	delete pRequest;
}
void Discovery::Start()
{
    time_t tNow = time(0);
    std::ifstream f("discovery.dat");
    
    if( f )
    {
	while( f )
	{
	    std::string line;
	    getline(f, line);
	    line = Trim(line);
	    
	    if( line.empty() || line.compare(0, 1, "#") == 0 )
		continue;
	    
	    std::vector<std::string> fields;
	    boost::split(fields, line, boost::is_any_of(" "));
	    
	    if( fields.size() < 2 )
		continue;
	    
	    uint32 t = 0;
	    if( fields.size() >= 3 )
		t = atoi(fields[2].c_str());
	    
	    if( t > 0 && tNow - t > 7 * 86400 ) // set cache to untested after 7 days since last query
		fields[0] = "U";
	    
	    if( fields[0] == "A" )
	    {
		AddCache( fields[1], gs_alive, t );
	    }
	    else if( fields[0] == "U" )
	    {
		AddCache( fields[1], gs_untested, t );
	    }
	    else if( fields[0] == "B" || fields[0] == "X" ) // X for compatibility with Shareaza DefaultServices.dat
	    {
		AddCache( fields[1], gs_banned, t );
	    }
	}
    }
    
    if( caches.empty() )
    {
	LoadDefault();
    }
    
    verb.bas << "We have " << caches.size() + banned_caches.size() << " discovery services" << verb.flush;
    
    std::vector<GWebCache*>::iterator i;
    int untested = 0, alive = 0;
    for( i = caches.begin(); i != caches.end(); i++ )
    {
	if( (*i)->status == gs_untested )
	    untested++;
	else if( (*i)->status == gs_alive )
	    alive++;
    }
    verb.bas << alive << " alive cache(s), " << untested << " untested cache(s), " << banned_caches.size() << " banned cache(s)" << verb.flush;
}
void Discovery::AddCache(const std::string& u, GWCStatus s, time_t lastq)
{
    // TODO: URL checks and normalization

    std::vector<GWebCache*>::iterator i;
    
    // TODO: Better duplicate checking
    for( i = caches.begin(); i != caches.end(); i++ )
    {
	if( (*i)->url == u )
	    return;
    }
    for( i = banned_caches.begin(); i != banned_caches.end(); i++ )
    {
	if( (*i)->url == u )
	    return;
    }
    
    GWebCache* cache = new GWebCache(u, lastq, s);
    
    if( s == gs_banned )
	banned_caches.push_back(cache);
    else
	caches.push_back(cache);
}
void Discovery::Tic()
{
    if( running && pRequest )
    {
	pRequest->Tic();
    }
    else if( !running && pRequest )
    {
	delete pRequest;
	pRequest = 0;
    }

    /*static time_t test = time(0);
    
    if( time(0) - test > 10 )
    {
	test = time(0);
	std::cout << "Known GWCs:\n";
	for( std::vector<GWebCache*>::iterator i = caches.begin(); i != caches.end(); i++ )
	{
	    std::cout << (*i)->url << "\n";
	}
	std::cout << "Cache count: " << caches.size() << "\n";
    }*/
    
    // TODO: Send update to GWC if we're in Hub mode and we're below 50% of our capacity
}
void Discovery::Query()
{
	if( running || pRequest != 0 )
	{
	    verb.dev << "Discovery::Query() while running!" << verb.flush;
	    return;
	}
	
	if( time(0) - last_query < 120 )
	{
	   // verb.dev << "Discovery: Tried to query too early, still " << (120 - (time(0) - last_query)) << " second(s)" << verb.flush;
	    return;
	}
	
	last_query = time(0);
	
	GWebCache* c;
	srand(time(0));
	c = caches[rand() % caches.size()];
	
	if( !c->CanQuery() )
	    return;
	
	running = true;
	
	pRequest = new GWebCacheRequest(this, false);
	pRequest->Query( c );
	
}

void Discovery::LoadDefault()
{
	verb.adv << "Loading default discovery services." << verb.flush;
	
	// default hard-coded GWebCaches
	AddCache("http://grantgalitz.com/Beacon/gwc.php");
	AddCache("http://gwc.cluephone.com/skulls.php");
	AddCache("http://gwc.frodoslair.net/skulls/skulls");
	AddCache("http://gwc.mitigated.net/gwc.php");
	AddCache("http://gweb.4octets.co.uk/skulls.php");
	AddCache("http://gweb2.4octets.co.uk/gwc.php");
	AddCache("http://silvers.servehttp.com/Beacon/gwc.php");
	AddCache("http://wc.neoboffins.com/");
	AddCache("http://gwc.lame.net/gwcii.php");
	AddCache("http://gofoxy.net/gwc/cgi-bin/fc");
	AddCache("http://gwc.iblinx.com:2108/gwc/cgi-bin/fc");
	AddCache("http://gwc.gofoxy.net:2108/gwc/cgi-bin/fc");
	AddCache("http://figgn.net/gwc/");
	AddCache("http://cache2.bazookanetworks.com/g2/bazooka.php");
	AddCache("http://bbs.robertwoolley.co.uk/GWebCache/skulls.php");
	AddCache("http://cache.trillinux.org/g2/bazooka.php");
	AddCache("http://dogma.cloud.bishopston.net:33559/");
	AddCache("http://gwc2.wodi.org/skulls.php");
	AddCache("http://gwc.guufshop.com/skulls/skulls.php");
	AddCache("http://karma.cloud.bishopston.net:33559/");

}
void Discovery::OnRequestFailed(GWebCache* cache, const std::string& reason)
{
    verb.bas << "Discovery services transaction failed, reason: " << reason << verb.flush;
    
    running = false;
    last_query = 0; // to query another cache instantly
    
    // Remove cache from list
    for( std::vector<GWebCache*>::iterator i = caches.begin(); i != caches.end(); i++ )
    {
	if( (*i)->url == cache->url )
	{
	    (*i)->status = gs_banned;
	    banned_caches.push_back(*i);
	    caches.erase(i);
	    return;
	}
    }
}
void Discovery::OnRequestComplete(GWebCache* cache)
{
    verb.bas << "Discovery services transaction successful. Saving learned services." << verb.flush;
    
    running = false;
    cache->status = gs_alive;
    
    std::ofstream f("discovery.dat");
    if( !f )
    {
	verb.dev << "Unable to save discovery.dat" << verb.flush;
	return;
    }
    
    f << "# Sharelin's DiscoveryServices\n";
    f << "# Format: status url timestamp\n";
    f << "# Status can be one of: A - cache is alive, U - untested cache, B - banned cache\n\n";
    
    for( std::vector<GWebCache*>::iterator i = caches.begin(); i != caches.end(); i++ )
    {
	if( (*i)->status == gs_alive )
	    f << "A ";
	else if ( (*i)->status == gs_untested )
	    f << "U ";
	
	f << (*i)->url << " " << (*i)->last_query << "\n";
    }
    
    f << "\n# Banned services\n\n";
    
    for( std::vector<GWebCache*>::iterator i = banned_caches.begin(); i != banned_caches.end(); i++ )
    {
	f << "B " << (*i)->url << "\n";
    }
    
}

GWebCache* Discovery::GetRandomAliveGWC(GWebCache* except)
{
    std::vector<GWebCache*> gwc;
    
    for( std::vector<GWebCache*>::iterator i = caches.begin(); i != caches.end(); i++ )
    {
	if( except == 0 && (*i)->status == gs_alive )
	    gwc.push_back( *i );
	else if( (*i)->url != except->url && (*i)->status == gs_alive )
	    gwc.push_back( *i );
    }
    
    srand(time(0));
    if( gwc.size() )
	return caches[rand() % caches.size()];
    else
	return 0;
}

GWebCacheRequest::GWebCacheRequest(Discovery* disc, bool update)
{
    isUpdate = update;
    pDiscovery = disc;
}
GWebCacheRequest::~GWebCacheRequest()
{
    if( !IsClosed() )
	Close();
}
void GWebCacheRequest::Query(GWebCache* cache)
{
    verb.bas << "Querying discovery service " << cache->url << verb.flush;
    
    tstart = time(0);
    headers_received = false;
    
    pCache = cache;
    pCache->last_query = tstart;
    
    URL u;
    if( !ParseURL(pCache->url, &u) )
    {
	// bad url, signal failure and exit
	pDiscovery->OnRequestFailed(pCache, "Bad URL");
	return;
    }
    
    // TODO: Async resolving or move that stuff into AsyncSocket class
    hostent* sve;
    sve = gethostbyname(u.sHost.c_str());
    if( sve == 0 )
    {
	pDiscovery->OnRequestFailed(pCache, "Can't resolve host");
	return;
    }
    
    uint32 addr;
    strncpy((char*)&addr, sve->h_addr, 4);
    
    if( !AsyncSocket::Connect(addr, u.nPort, 10) )
    {
	pDiscovery->OnRequestFailed(pCache, "Connect error");
	return;
    }    
}
void GWebCacheRequest::Tic()
{
    if( time(0) - tstart > 30 )
    {
	Close();
	pDiscovery->OnRequestFailed(pCache, "HTTP request timed out");
	return;
    }
}
void GWebCacheRequest::OnConnect()
{
    std::string r, uri;
    URL u;
    
    ParseURL(pCache->url, &u);
    
    uri = u.sURI + "?net=gnutella2&get=1&support=1&getnetworks=1&ping=1&client=";
    uri += VENDOR_CODE;
    uri += CLIENT_VERSION;
    
    GWebCache* add = pDiscovery->GetRandomAliveGWC(pCache);
    if( add != 0 )
	uri += "&url=" + UrlEncodeString(add->url);
    
    if( isUpdate )
    {
	// TODO: add update params
    }
    
    r = "GET " + uri + " HTTP/1.0\r\n"; // HTTP/1.0 to avoid chunked encoding
    r+= "Host: " + u.sHost + "\r\n";
    r+= "User-Agent: ";
    r+= CLIENT_NAME;
    r+= " ";
    r+= CLIENT_VERSION;
    r+= "\r\n";
    r+= "Connection: close\r\n";
    r+= "\r\n";
    
    SendString(r);
}
void GWebCacheRequest::OnReceive()
{
    int n;
    byte buf[4096];
    bzero( (char*)&buf, sizeof(buf));
    
    n = Receive(buf, 4096);
    
    if( n > 0 )
    {
	in_buff.Put(buf, n);
	
	if( in_buff.Size() > 32768 )
	{
	    verb.adv << "WARNING! Buffer overflow in GWebCacheRequest::OnReceive()" << verb.flush;
	    Close();
	    pDiscovery->OnRequestFailed(pCache, "buffer overflow");
	    return;
	}
	
	if( !headers_received ) // HTTP handling
	{
	    std::string reply, headers;
	    in_buff.PopString(reply);
	    uint32 r;
	    r = reply.find("\r\n\r\n");
	    
	    if( r == std::string::npos )
		return;
	    
	    headers = reply.substr(0, r);
	    if( reply.size() - headers.size() - 4 > 0 )
		in_buff.Put( reply.substr(r + 4) );
	    headers_received = true;
	    
	    if( headers.compare(9, 3, "200") != 0 )
	    {
		Close();
		pDiscovery->OnRequestFailed(pCache, headers.substr(0, headers.find("\r\n")));
		return;
	    }
	    
	}
	
	// do not combine with above
	if( headers_received ) // GWC response
	{
	    std::string rep;
	    std::vector<std::string> lines;
	    std::vector<std::string> fields;
	    
	    in_buff.PopString(rep);
	    
	    boost::replace_all(rep, "\r\n", "\n");
	    boost::replace_all(rep, "\r", "\n");
	    boost::replace_all(rep, "\n\n", "\n");
	    
	    boost::split(lines, rep, boost::is_any_of("\n"));
	    
	    for( std::vector<std::string>::iterator i = lines.begin(); i != lines.end(); i++ )
	    {
		boost::split(fields, *i, boost::is_any_of("|"));
		
		char c;
		c = *fields[0].substr(0, 1).c_str();
		
		switch( c )
		{
		    case 'H':
		    case 'h':
			if( fields.size() >= 2 && IsIP(fields[1].c_str()) )
			{
			    retr_hosts.push_back(fields[1]);
			}
			break;
		    case 'U':
		    case 'u':
			if( fields.size() >= 2 )
			{
			    URL u;
			    if( ParseURL(fields[1], &u) )
			    {
				retr_urls.push_back(fields[1]);
			    }
			}
			break;
		    case 'I':
		    case 'i':
			retr_infos.push_back(*i);
			break;
		    default:
			break;
		}
	    }
	    
	    if( lines.back() != "" )
		in_buff.Put(lines.back());
	}
    }
    else
    {
	Close();
	pDiscovery->OnRequestFailed(pCache, "Error in socket");
	return;
    }
}
void GWebCacheRequest::OnClose(int err)
{
    bool g2support;
    
    switch( err )
    {
	case 0:
	    verb.dev << "GWC connection closed by remote host" << verb.flush;
	    verb.dev << "h: " << retr_hosts.size() << " u: " << retr_urls.size() << " i: " << retr_infos.size() << verb.flush;
	    
	    if( retr_hosts.size() == 0 && retr_urls.size() == 0 && retr_infos.size() == 0 )
	    {
		pDiscovery->OnRequestFailed(pCache, "Unparseable GWC response");
		return;
	    }
	    
	    // check if cache supports G2 before adding hosts and urls from it
	    g2support = false;
	    for( std::vector<std::string>::iterator i = retr_infos.begin(); i != retr_infos.end(); i++ )
	    {
		std::vector<std::string> fields;
		
		boost::split(fields, *i, boost::is_any_of("|"));
		
		if( fields.size() >= 2 )
		{
		    std::string sf;
		    sf = ToLower(fields[1]);
		    
		    if( sf == "support" && fields.size() >= 3 )
		    {
			if( ToLower(fields[2]) == "gnutella2" )
			    g2support = true;
		    }
		    
		    if( sf == "pong" && fields.size() >= 4 )
		    {
			std::vector<std::string> nets;
			nets = boost::split(nets, fields[3], boost::is_any_of("-"));
			
			for( uint32 j = 0; j < nets.size(); j++ )
			{
			    if( ToLower(nets[j]) == "gnutella2" )
				g2support = true;
			}
		    }
		    
		    if( sf == "access" && fields.size() >= 4 )
		    {
			uint32 tp;
			
			if( sscanf( fields[3].c_str(), "%u", &tp ) == 1 )
			    pCache->last_query += tp;
		    }
		    
		    if( sf == "force" && fields.size() >= 3 && ToLower(fields[2]) == "remove" )
		    {
			pDiscovery->OnRequestFailed(pCache, "cache wants to be removed");
			return;
		    }
		    
		    if( sf == "networks" && fields.size() >= 3 )
		    {
			for( uint32 j = 2; j < fields.size(); j++ )
			{
			    if( ToLower(fields[j]) == "gnutella2" )
				g2support = true;
			}
		    }
		    
		    if( sf == "nets" && fields.size() >= 3 )
		    {
			std::vector<std::string> nets;
			boost::split(nets, fields[2], boost::is_any_of("-"));
			
			for( uint32 j = 0; j < nets.size(); j++ )
			{
			    if( ToLower(nets[j]) == "gnutella2" )
				g2support = true;
			}
		    }
		}
	    }
	    
	    if( g2support )
	    {
		// queried cache supports G2, add hosts and urls
		
		time_t t = time(0);
		
		for( uint32 j = 0; j < retr_hosts.size(); j++ )
		{
		    address4 a(retr_hosts[j]);
		    hub_cache.Add(a, t);
		}
		
		for( uint32 j = 0; j < retr_urls.size(); j++ )
		{
		    pDiscovery->AddCache(retr_urls[j]);
		}
		
		pDiscovery->OnRequestComplete(pCache);
	    }
	    else
	    {
		pDiscovery->OnRequestFailed(pCache, "Gnutella2 not supported");
	    }
	    
	    break;
	case 60:
	    pDiscovery->OnRequestFailed(pCache, "connection timed out");
	    break;
	default:
	    pDiscovery->OnRequestFailed(pCache, "connection closed");
	    break;
    }
}