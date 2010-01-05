/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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

#include <fstream>
#include "settings.hpp"
#include "verbose.hpp"
#include <stdexcept>
#include "misc.hpp"
#include <boost/algorithm/string.hpp>

extern Verbose verb;
const std::string configFile = "sharelin.conf";


Settings::Settings()
{
	general.userName = 		"User";
	general.statisticsFile = 		"";
	general.incompleteFolder = 	"incomplete";
	general.completeFolder = 	"complete";

	net.queueSize =		10;
	net.maxHubs = 		2;
	net.maxBwIn = 		32;
	net.maxBwOut = 		32;
	net.listenPort = 		6349;
	net.listenIp = 		0;
	net.maxUploads = 		6;
	net.maxDownloads = 	50;
	net.maxFiles = 50;
	net.pollMin =			40;
	net.pollMax = 		120;
	net.uploadsPerHost =	2;
	net.directAble	=	0;
	net.qkeyPeriod = 		60 * 60;

	webui.port =		0; //off if 0

	telnet.port =		0; //off if 0

	share.hashRate = 		0; //MBps
}

void Settings::Save()
{
	std::ofstream f(configFile.c_str());
	if(!f.good())
		throw std::runtime_error("Can't open file " + configFile); 

	f << opt::userName << " = " << general.userName << std::endl;
	f << opt::statisticsFile << " = " << general.statisticsFile << std::endl;
	f << opt::maxHubs << " = " << net.maxHubs << std::endl;
	f << opt::maxBwIn << " = " << net.maxBwIn / 1024 << std::endl;
	f << opt::maxBwOut << " = " << net.maxBwOut / 1024 << std::endl;
	f << opt::listenPort << " = " << net.listenPort << std::endl;
	f << opt::listenIp << " = " << IpToString(net.listenIp) << std::endl;
	f << opt::maxUploads << " = " << net.maxUploads << std::endl;
	f << opt::maxDownloads << " = " << net.maxDownloads << std::endl;
	f << opt::maxFiles << " = " << net.maxFiles << std::endl;
	f << opt::directAble << " = " << net.directAble << std::endl;
	f << opt::hashRate << " = " << share.hashRate << std::endl;
	f << opt::complete << " = " << general.completeFolder << std::endl;
	f << opt::incomplete << " = " << general.incompleteFolder << std::endl;
	f << opt::uploadsPerHost << " = " << net.uploadsPerHost << std::endl;
	f << opt::queueSize << " = " << net.queueSize << std::endl;
	f << opt::webuiPort << " = " << webui.port << std::endl;
	f << opt::webuiStyle << " = " << webui.style << std::endl;

	f << opt::share << " = ";
	for(Share::SharedFolders::iterator i = share.folders.begin(); i != share.folders.end(); ++i) 
		f << *i << ";";
	f << std::endl;
	
	f << opt::remoteRanges << " = ";
	for(IpRanges::iterator i = general.remoteIpRanges.begin(); i != general.remoteIpRanges.end(); ++i) 
	{
		if(i != general.remoteIpRanges.begin()) 
			f << ", ";
		f << IpToString(i->first);
		if(i->second) 
			f << "-" + IpToString(i->second);
	}
	f << std::endl;
	
	f << opt::telnetPort << " = " << telnet.port << std::endl;
	
}

void Settings::Load()
{
	using namespace boost;
	std::ifstream f(configFile.c_str());
	if(!f.good())
		throw std::runtime_error("Can't open file " + configFile);

	std::string line;
	while(std::getline(f, line))
	{
		std::stringstream s(line);
		std::string option;
		char delim;
		if((s >> option >> delim) && delim == '=' && option[0] != '#')
		{
			if(iequals(option, opt::maxHubs)) s >> net.maxHubs;
			else if(iequals(option, opt::maxBwIn)) 
			{
				s >> net.maxBwIn;
				net.maxBwIn *= 1024;
			}
			else if(iequals(option, opt::maxBwOut))
			{
				s >> net.maxBwOut;
				net.maxBwOut *= 1024;
			}
			else if(iequals(option, opt::listenPort)) s >> net.listenPort;
			else if(iequals(option, opt::queueSize)) s >> net.queueSize;
			else if(iequals(option, opt::maxUploads)) s >> net.maxUploads;
			else if(iequals(option, opt::maxDownloads)) s >> net.maxDownloads;
			else if(iequals(option, opt::maxFiles)) s >> net.maxFiles;
			else if(iequals(option, opt::directAble)) s >> net.directAble;
			else if(iequals(option, opt::uploadsPerHost)) s >> net.uploadsPerHost;
			else if(iequals(option, opt::userName)) s >> general.userName;
			else if(iequals(option, opt::statisticsFile)) s >> general.statisticsFile;
			else if(iequals(option, opt::complete)) s >> general.completeFolder;
			else if(iequals(option, opt::incomplete)) s >> general.incompleteFolder;
			else if(iequals(option, opt::telnetPort)) s >> telnet.port;
			else if(iequals(option, opt::webuiPort)) s >> webui.port;
			else if(iequals(option, opt::hashRate)) s >> share.hashRate;
			else if(iequals(option, opt::webuiStyle)) s >> webui.style;
			else if(iequals(option, opt::share))
			{
				share.folders.clear();
				std::string strFolders;
				std::getline(s, strFolders);
				split(share.folders, strFolders, is_any_of(";"));
				for(Share::SharedFolders::iterator i = share.folders.begin(); i != share.folders.end(); ++i)
				{
					trim(*i);
					trim_left_if(*i, is_any_of("/"));
				}
			}
			else if(iequals(option, opt::remoteRanges))
			{
				typedef std::vector<std::string> StringVector;
				StringVector ranges;
				std::string strRanges;
				std::getline(s, strRanges);
				split(ranges, strRanges, is_any_of(","));

				for(StringVector::iterator i = ranges.begin(); i != ranges.end(); ++i)
					trim(*i);

				for(StringVector::iterator i = ranges.begin(); i != ranges.end(); ++i)
				{
					std::string strIp1;
					std::stringstream srange;
					if(srange >> strIp1) 
					{
						std::string strIp2 = strIp1;
						char ipDelim;
						srange >> ipDelim >> strIp2;
						try
						{
							general.remoteIpRanges[StringToIp(strIp1)] = StringToIp(strIp2);
						}
						catch(std::runtime_error& e)
						{
						}
					}
				}
			}
		}
	}
}
