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
#include "misc.h"
#include "verbose.h"
#include "settings.h"
#include <stdlib.h>
#include "statistics.h"
extern Settings settings;
extern Verbose verbose;

const std::string key_total_upload = 		"TotalUpload";
const std::string key_max_uptime = 		"MaxUptime";

Statistics::Statistics()
{
	enabled = false;
	
}

void Statistics::Enable()
{
	upload = 0;
	total_upload = 0;
	time_started = time(0);
	max_uptime = 0;
	time_saved = time(0);
	if( !settings.general.stats_file.empty() )
	{
		enabled = true;
		std::ifstream f(settings.general.stats_file.c_str());
		std::string s;
		while(f) {
			std::string name, value;
			f >> name >> value;
			if(name == key_total_upload) total_upload = atoi(value.c_str());
			else if(name == key_max_uptime) max_uptime = atoi(value.c_str());
		}
		verb.bas << "Statistics enabled" << verb.flush;
	}
	else 
		verb.bas << "Statistics disabled" << verb.flush;
}

void Statistics::Save()
{
	MLock lock(mx_save);
	time_saved = time(0);
	
	std::ofstream f(settings.general.stats_file.c_str());
	if( !f.good() ) {
		verb.fix << "Statistics::Save !f.good()" << verb.flush;
		return;
	}
	f << key_total_upload << " " << total_upload << std::endl;
	f << key_max_uptime << " " <<  max_uptime << std::endl;
	f.close();
}
void Statistics::Update()
{
	if( !enabled ) return;
	//uploaded_mb += uploaded_bytes / (1024 * 1024);
	//uploaded_bytes = uploaded_bytes % (1024 * 1024);
	
	time_t uptime = time(0) - time_started;
	if (uptime > max_uptime) max_uptime = uptime;
	
	if(time_saved + 5 * 60 > time(0)) return; //too early to save
	Save();
	
}

void Statistics::Uploaded(uint n)
{
	upload += n / 1024;
	total_upload += n / 1024;
//	uploaded_gb += uploaded_b / (1024 * 1024 * 1024);
//	uploaded_b = uploaded_b % (1024 * 1024 * 1024);
	
	Update();
}

Statistics::~Statistics()
{
	if( enabled ) Save();
}
