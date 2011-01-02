/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov <savthe@gmail.com>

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

#ifndef SETTINGSSTORAGE_HPP
#define SETTINGSSTORAGE_HPP

#include <vector>
#include <ipsegment.hpp>
#include <types.hpp>

namespace Settings {

struct Storage
{
	typedef std::vector<std::string> SharedFolders;

	enum {YES, NO, AUTO};

	struct 
	{
		std::string userName;
		std::string statisticsFile;
		std::string incomplete;
		std::string complete;
		std::vector<IpSegment> uisegments;
		uint logSize; //mb
	} general;
	
	struct  
	{
		uint maxHubs;
		uint maxBwIn;
		uint maxBwOut;
		uint16 listenPort;
		Ip::Address listenIp;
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
	
	struct 
	{
		SharedFolders folders;
		uint hashRate;
	} share;
	
	struct 
	{
		std::string style;
		uint16 port;
		uint pageLines;
	} telnet;

	struct 
	{
		std::string style;
		uint16 port;
		uint pageLines;
	} webui;

	void Load(const std::string&);
	void Save(const std::string&);
	void Init(const std::string&);
	void Set(const std::string& name, const std::string& value);
};

} //namespace Settings

#endif //SETTINGSSTORAGE_HPP

