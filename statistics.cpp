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
Statistics::Statistics()
{
	enabled = false;
	
}

void Statistics::Enable()
{
	uploaded_mb = 0;
	uploaded_bytes = 0;
	time_started = time(0);
	max_uptime = 0;
	time_saved = time(0);
	if( !settings.general.stats_file.empty() )
	{
		enabled = true;
		std::ifstream f(settings.general.stats_file.c_str());
		std::string s;
		while(getline(f, s)) {
			int sep_pos = s.find(":");
			if(sep_pos != std::string::npos) {
				std::string name = ToLower(Trim(s.substr(0, sep_pos)));
				std::string value = Trim(s.substr(sep_pos + 1));
				if(name == "maxuptime") max_uptime = atoi(value.c_str());
				else if(name == "uploadedmb") uploaded_mb = atoi(value.c_str());
			}
		}
		verbose.Print("Statistics enabled");
	}
	else 
		verbose.Print("Statistics disabled");
}

void Statistics::Save()
{
	MLock lock(mx_save);
	time_saved = time(0);
	
	std::ofstream f(settings.general.stats_file.c_str());
	if( !f.good() ) {
		verbose.Fixme("Statistics::Save !f.good()");
		return;
	}
	f << "MaxUptime: " << max_uptime << std::endl;
	f << "UploadedMB: " << uploaded_mb << std::endl;
	f.close();
}
void Statistics::Update()
{
	if( !enabled ) return;
	uploaded_mb += uploaded_bytes / (1024 * 1024);
	uploaded_bytes = uploaded_bytes % (1024 * 1024);
	
	uint32 uptime = time(0) - time_started;
	if (uptime > max_uptime) max_uptime = uptime;
	
	if(time_saved + 5 * 60 > time(0)) return; //too early to save
	Save();
	
}

void Statistics::Uploaded(int n)
{
	uploaded_bytes += n;
	Update();
}

Statistics::~Statistics()
{
	if( enabled ) Save();
}
