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

#ifndef SETTINGSDEFS_HPP
#define SETTINGSDEFS_HPP

namespace Settings {

enum {YES, NO, AUTO};

namespace Options {
	const char userName[] = 		"UserName";
	const char maxHubs[] =			"MaxHubs";
	const char statisticsFile[] = 		"Statistics";
	const char maxBwIn[] = 			"MaxBWin";
	const char maxBwOut[] = 		"MaxBWout";
	const char listenPort[] = 		"ListenPort";
	const char listenIp[] = 		"ListenIP";
	const char maxUploads[] = 		"MaxUploads";
	const char maxDownloads[] = 		"MaxDownloads";
	const char maxFiles[] = 		"MaxConcurrentFiles";
	const char firewalled[] = 		"firewalled";
	const char share[] = 			"Share";
	const char telnetPort[] = 		"TelnetPort";
	const char queueSize[] =	 	"QueueSize";
	const char uploadsPerHost[] = 		"UploadsPerHost";
	const char webuiPort[] = 		"WebUIPort";
	const char webuiAllowIp[] = 		"WebUIAllowIP";
	const char remotePort[] = 		"RemotePort";
	const char remoteRanges[] = 		"RemoteRanges";
	const char complete[] = 		"Complete";
	const char incomplete[] = 		"Incomplete";
	const char hashRate[] = 		"HashRate";
	const char webuiStyle[] = 		"WebUIStyle";
	const char webuiPageLines[] = 		"WebUIPageLines";
	const char telnetStyle[] = 		"TelnetStyle";
	const char telnetPageLines[] = 		"TelnetPageLines";
	const char logSize[] = 			"LogSize";
} //namespace Options

};

#endif //SETTINGSDEFS_HPP

