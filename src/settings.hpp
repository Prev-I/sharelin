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

#ifndef SETTINGS_HPP
#define SETTINGS_HPP
#include "types.hpp"
#include <map>
#include <vector>
#include <string>


namespace opt {
const std::string userName = 		"UserName";
const std::string statisticsFile = 		"Statistics";
const std::string maxHubs = 			"MaxHubs";
const std::string maxBwIn = 		"MaxBWin";
const std::string maxBwOut = 		"MaxBWout";
const std::string listenPort = 		"ListenPort";
const std::string listenIp = 		"ListenIP";
const std::string maxUploads = 		"MaxUploads";
const std::string maxDownloads = 		"MaxDownloads";
const std::string maxFiles = 			"MaxConcurrentFiles";
const std::string directAble = 		"DirectAble";
const std::string share = 			"Share";
const std::string telnetPort = 		"TelnetPort";
const std::string queueSize =	 	"QueueSize";
const std::string uploadsPerHost = 	"UploadsPerHost";
const std::string webuiPort = 		"WebUIPort";
const std::string webuiAllowIp = 		"WebUIAllowIP";
const std::string remotePort = 		"RemotePort";
const std::string remoteRanges = 		"RemoteRanges";
const std::string complete = 			"Complete";
const std::string incomplete = 		"Incomplete";
const std::string hashRate = 		"HashRate";
const std::string webuiStyle = 		"WebUIStyle";
}

struct Settings
{
	typedef std::map<int32, int32> IpRanges;

	struct General 
	{
		std::string userName;
		std::string statisticsFile;
		std::string incompleteFolder;
		std::string completeFolder;
		IpRanges remoteIpRanges;
	} general;
	
	struct Net 
	{
		uint maxHubs;
		uint maxBwIn;
		uint maxBwOut;
		uint16 listenPort;
		uint32 listenIp;
		uint maxUploads;
		uint maxDownloads;
		uint maxFiles;
		uint queueSize;
		uint pollMin;
		uint pollMax;
		uint uploadsPerHost;
		uint directAble; //0-auto, 1-yes, 2-no
		uint qkeyPeriod;
	} net;
	
	struct Share 
	{
		typedef std::vector<std::string> SharedFolders;
		SharedFolders folders;
		uint hashRate;
	} share;
	
	struct Telnet
	{
		uint16 port;
	} telnet;

	struct WebUI 
	{
		std::string style;
		uint16 port;
	} webui;

	Settings();

	//bool Reset();
	void Load();
	void Save();
};

#endif //SETTINGS_HPP

