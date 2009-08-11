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

#include "misc.h"
#include <fstream>
#include <arpa/inet.h>
#include "settings.h"
#include "verbose.h"
#include <iostream>

extern Verbose verb;

const char* value_type = "value of incorrect type";

Settings::Settings()
{
	general.user_name = 		"User";
	general.stats_file = 		"";
	general.incomplete_folder = 	"incomplete";
	general.complete_folder = 	"complete";
	net.queue_size =		10;
	net.max_hubs = 		2;
	net.max_bw_in = 		32;
	net.max_bw_out = 		32;
	net.listen_port = 		6349;
	net.listen_ip = 		0;
	net.max_uploads = 		6;
	net.max_downloads = 	50;
	net.max_files = 50;
	net.webui_port =		0; //off if 0
	net.telnet_port =		0; //off if 0
	net.webui_allowed = 	0;
	net.poll_min =			40;
	net.poll_max = 		120;
	net.uploads_per_host =	2;
	net.direct_able	=	0;
	net.qkey_period = 		60 * 60;
	net.max_search_results = 1000 * 5;
	net.max_search_time = 	5 * 60;
	net.remote_port = 		0;
	lib.hash_rate = 		0; //MBps
}

void Settings::Save(const std::string& fname)
{
	std::ofstream f(fname.c_str());
	if(!f) return; //TODO make error check
	f << opt::user_name << " = " << general.user_name << std::endl;
	
	if(general.stats_file.empty()) f << "#";
	f << opt::stats_file << " = " << general.stats_file << std::endl;
	
	f << opt::max_hubs << " = " << net.max_hubs << std::endl;
	f << opt::max_bw_in << " = " << net.max_bw_in / 1024 << std::endl;
	f << opt::max_bw_out << " = " << net.max_bw_out / 1024 << std::endl;
	f << opt::listen_port << " = " << net.listen_port << std::endl;
	f << opt::listen_ip << " = " << IpToStr(net.listen_ip) << std::endl;
	f << opt::max_uploads << " = " << net.max_uploads << std::endl;
	f << opt::max_downloads << " = " << net.max_downloads << std::endl;
	f << opt::max_files << " = " << net.max_files << std::endl;
	f << opt::direct_able << " = " << net.direct_able << std::endl;
	f << opt::hash_rate << " = " << lib.hash_rate << std::endl;
	f << opt::complete << " = " << general.complete_folder << std::endl;
	f << opt::incomplete << " = " << general.incomplete_folder << std::endl;
	f << opt::uploads_per_host << " = " << net.uploads_per_host << std::endl;
	f << opt::queue_size << " = " << net.queue_size << std::endl;
	f << opt::webui_port << " = " << net.webui_port << std::endl;
	f << opt::remote_port << " = " << net.remote_port << std::endl;
	f << "WebUIStyle = " << webui.style << std::endl;
	if(net.webui_allowed)
		f << opt::webui_allowip << " = " << IpToStr(net.webui_allowed) << std::endl;
	else 
		f << opt::webui_allowip << " = 0" << std::endl;
	
	f << opt::share << " = ";
	std::vector<std::string>::iterator i;
	for(i = lib.folders.begin(); i != lib.folders.end(); i++) {
		f << *i << ";";
	}
	f << std::endl;
	
	f << opt::remote_ranges << " = ";
	IpRanges::iterator ir;
	for(ir = net.remote_ui_ranges.begin(); ir != net.remote_ui_ranges.end(); ir++) {
		if(ir != net.remote_ui_ranges.begin()) f << ", ";
		
		f << IpToStr(ir->first);
		
		if(ir->second) f << "-" + IpToStr(ir->second);
	}
	f << std::endl;
	
	f << opt::telnet_port << " = " << net.telnet_port << std::endl;
	
}

void BadLine(int n, std::string msg)
{
	std::cout << "Line " << n << ": ";
	std::cout << msg << std::endl;
}

bool Settings::Load()
{
	
	if(!FileExists(config_file.c_str())) {
		verb.bas << config_file << " not found. It will be created with default settings. You should tweak it manually." << verb.flush;
		Save(config_file);
		return true;
	}
	
	std::ifstream fin(config_file.c_str());
	
	int n = 0;
	while(fin) {
		n++;
		std::string line;
		getline(fin, line);
		line = Trim(line);
		if(line.size() == 0) continue;
		if(line[0] == '#') continue;
		if(line.find("=") == std::string::npos || line[0] == '=') {
			BadLine(n, "can't parse. Skipping.");
			continue;
		}
		
		int pos = line.find("=");
		std::string param = ToLower(Trim(line.substr(0, pos)));
		std::string value = Trim(line.substr(pos + 1));
		if(param.size() == 0 || value.size() == 0) {
			BadLine(n, "can't parse. Skipping.");
			continue;
		}
		
		try {
			Set(param, value);
		}
		catch(opt::error err)
		{
			BadLine(n, err.text);
		}
		
	}
	return true;
}
unsigned int uint_val(std::string vl)
{
	if(!IsUInt(vl.c_str())) throw opt::error(value_type);
	return atoi(vl.c_str());
}

uint32 ip_val(std::string vl)
{
	if(!IsIP(vl.c_str())) throw opt::error(value_type);
	return inet_addr(vl.c_str());
}

void Settings::Set(std::string pr, std::string vl)
{
//	std::cout << "VL: " << vl << std::endl;
	pr = ToLower(pr);
	if( pr == ToLower(opt::max_hubs) ) net.max_hubs = uint_val(vl);
	else if( pr == ToLower(opt::max_bw_in) ) net.max_bw_in = uint_val(vl) * 1024;
	else if( pr == ToLower(opt::max_bw_out) ) net.max_bw_out = uint_val(vl) * 1024;
	else if( pr == ToLower(opt::listen_port) ) net.listen_port = uint_val(vl);
	else if( pr == ToLower(opt::queue_size) ) net.queue_size = uint_val(vl);
	else if( pr == ToLower(opt::max_uploads) ) net.max_uploads = uint_val(vl);
	else if( pr == ToLower(opt::max_downloads) ) net.max_downloads = uint_val(vl);
	else if( pr == ToLower(opt::max_files) ) net.max_files = uint_val(vl);
	else if( pr == ToLower(opt::direct_able) ) net.direct_able = uint_val(vl);
	else if( pr == ToLower(opt::uploads_per_host) ) net.uploads_per_host = uint_val(vl);
	else if( pr == ToLower(opt::user_name) ) general.user_name = vl;
	else if( pr == ToLower(opt::stats_file) ) general.stats_file = vl;
	else if( pr == ToLower(opt::complete) ) general.complete_folder = vl;
	else if( pr == ToLower(opt::incomplete) ) general.incomplete_folder = vl;
	else if( pr == ToLower(opt::telnet_port) ) net.telnet_port = uint_val(vl);
	else if( pr == ToLower(opt::webui_port) ) net.webui_port = uint_val(vl);
	else if( pr == ToLower(opt::remote_port) ) net.remote_port = uint_val(vl);
	else if( pr == ToLower(opt::hash_rate) ) lib.hash_rate = uint_val(vl);
	else if( pr == "webuistyle" ) webui.style = vl;
	else if( pr == ToLower(opt::webui_allowip) ) {
		if(vl == 0) net.webui_allowed = 0;
		else
			net.webui_allowed = StrToIp(vl);
	}
	else if( pr == ToLower(opt::share) ) {
		lib.folders.clear();
		std::vector <std::string> folders;
		SplitStr(vl, folders, ";");
		for(uint i = 0; i < folders.size(); i++) {
			std::string s = Trim(folders[i]);
			if(s.size() == 0) continue;
			if( *(s.end() - 1) == '/' ) s.erase(s.end() - 1);
			lib.folders.push_back(s);
		}
	}
	else if( pr == ToLower(opt::remote_ranges) ) {
		if(vl == "0.0.0.0") {
			net.remote_ui_ranges[0] = 0;
			return;
		}
		
		std::vector<std::string> vec_ranges;
		SplitStr(vl, vec_ranges, ",");
		std::vector<std::string>::iterator i;
		for(i = vec_ranges.begin(); i != vec_ranges.end(); i++) {
			std::string str_range = Trim(*i);
			
			size_t sep = str_range.find("-");
			int32 ip1, ip2 = 0;
			ip1 = StrToIp(str_range.substr(0, sep));
			if(sep != std::string::npos)
				ip2 = StrToIp(str_range.substr(sep + 1));
			
			if(ip1) 
				net.remote_ui_ranges[ip1] = ip2;
		}
	}
	else if( pr == ToLower(opt::listen_ip) ) net.listen_ip = ip_val(vl);
	else {
		std::cout << "Unknown option: " << pr << " = " << vl << std::endl;
	}
}


