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

#ifndef SETTINGS_H
#define SETTINGS_H
#include "types.h"
#include <map>
#include <vector>
#include <string>

typedef std::map<int32, int32> IpRanges;

const std::string config_file = "sharelin.conf";

namespace opt {
const std::string user_name = 		"UserName";
const std::string stats_file = 		"Statistics";
const std::string max_hubs = 			"MaxHubs";
const std::string max_bw_in = 		"MaxBWin";
const std::string max_bw_out = 		"MaxBWout";
const std::string listen_port = 		"ListenPort";
const std::string listen_ip = 		"ListenIP";
const std::string max_uploads = 		"MaxUploads";
const std::string max_downloads = 		"MaxDownloads";
const std::string max_files = 			"MaxConcurrentFiles";
const std::string direct_able = 		"DirectAble";
const std::string share = 			"Share";
const std::string telnet_port = 		"TelnetPort";
const std::string queue_size =	 	"QueueSize";
const std::string uploads_per_host = 	"UploadsPerHost";
const std::string webui_port = 		"WebUIPort";
const std::string webui_allowip = 		"WebUIAllowIP";
const std::string remote_port = 		"RemotePort";
const std::string remote_ranges = 		"RemoteRanges";
const std::string complete = 			"Complete";
const std::string incomplete = 		"Incomplete";
const std::string hash_rate = 		"HashRate";
struct error{
	std::string text;
	error(std::string s) {text = s;}
};
}

struct Settings{
	struct General {
		std::string user_name;
		std::string stats_file;
		std::string incomplete_folder;
		std::string complete_folder;
	} general;
	
	struct Net {
		uint max_hubs;
		int max_bw_in;
		int max_bw_out;
		int listen_port;
		int listen_ip;
		int webui_port;
		int telnet_port;
		int webui_allowed;
		int max_uploads;
		int max_downloads;
		int max_files;
		uint queue_size;
		int poll_min;
		int poll_max;
		int uploads_per_host;
		int direct_able; //0-auto, 1-yes, 2-no
		int qkey_period;
		int max_search_results;
		int max_search_time;
		IpRanges remote_ui_ranges;
		int remote_port;
	} net;
	
	struct Lib {
		std::vector<std::string> folders;
		uint hash_rate;
	} lib;
	
	struct WebUI {
		bool expanded_downloads;
		WebUI(): expanded_downloads(false) {};
		std::string style;
	} webui;
	Settings();
	bool Reset();
	bool Load();
	void Save(const std::string& fname);
	void Set(std::string pr, std::string val);
	
	
};

//extern Settings settings;

#endif //SETTINGS_H

