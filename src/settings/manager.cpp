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

#include <iostream>

#include <boost/lexical_cast.hpp>
#include <boost/algorithm/string.hpp>

#include <foreach.hpp>
#include <env.hpp>
#include "manager.hpp"
#include "storage.hpp"
#include "defs.hpp"
#include "../system.hpp"

using boost::lexical_cast;
using boost::trim;
using boost::trim_copy;
using boost::iequals;
using boost::is_any_of;
using boost::split;
using boost::trim_right_if;

namespace {

inline std::string ConfigFile() 
{
	return System::Home() + "/sharelin.conf";
}

void SplitValues(const std::string& s, std::string& name, std::string& value, char delim)
{
	const std::string::size_type i = s.find(delim);
	if(i == std::string::npos) throw std::runtime_error("Delimiter not found");
	name = trim_copy(s.substr(0, i));
	value = trim_copy(s.substr(i + 1));
}

} //namespace 

namespace Settings {

Manager::Manager()
{
	pStorage_ = new Storage;
}

Manager::~Manager()
{
	delete pStorage_;
}

void Manager::SetDefaultValues()
{
	pStorage_->general.userName = 		"User";
	pStorage_->general.statisticsFile = 	"";
	pStorage_->general.incomplete = 	System::Home() + "/incomplete";
	pStorage_->general.complete = 		System::Home() + "/complete";
	pStorage_->general.logSize = 		5;

	pStorage_->net.queueSize =		10;
	pStorage_->net.maxHubs = 		2;
	pStorage_->net.maxBwIn = 		32 * 1024;
	pStorage_->net.maxBwOut = 		32 * 1024;
	pStorage_->net.listenPort = 		6349;
	pStorage_->net.listenIp = 		0;
	pStorage_->net.maxUploads = 		6;
	pStorage_->net.maxDownloads = 		50;
	pStorage_->net.maxFiles = 		50;
	pStorage_->net.pollMin =		40;
	pStorage_->net.pollMax = 		120;
	pStorage_->net.uploadsPerHost =		2;
	pStorage_->net.firewalled =		AUTO;
	pStorage_->net.qkeyPeriod = 		60 * 60;

	pStorage_->webui.port =			0; //off if 0
	pStorage_->webui.style = 		"default";
	pStorage_->webui.pageSize = 		50;

	pStorage_->telnet.port =		0; //off if 0
	pStorage_->telnet.style = 		"default";
	pStorage_->telnet.pageSize = 		20;

	pStorage_->share.hashRate = 		0; //MBps
}


void Manager::Start()
{
	SetDefaultValues();

	try { Load(); }
	catch (std::exception& eload)
	{
		System::LogBas() << "Couldn't load settings: " 
			<< eload.what()  << ". Using default values." << std::endl;
		try { Save(); }
		catch(std::exception& esave)
		{
			System::LogBas() << "Couldn't save settings: "
				<< esave.what() << std::endl;
		}
		System::LogBas() << "Please edit settings manually and restart application" << std::endl;
		throw;
	}
}

void Manager::Load()
{
	System::LogBas() << "Loading settings from " << ConfigFile() << std::endl;
	std::ifstream f(ConfigFile().c_str());

	if(!f.good()) throw std::runtime_error("Couldn't open file");

	std::string line;
	int lineNumber = 0;
	while(std::getline(f, line))
	{
		++lineNumber;
		if(line.empty() || line[0] == '#') continue;

		std::string name;
		std::string value;
		try
		{
			SplitValues(line, name, value, '=');
			SetOption(name, value);
		}
		catch (std::exception& e)
		{
			System::LogBas() << "Bad option on line " 
				<< lineNumber << " What: " << e.what() << std::endl;
		}
	}
}

void Manager::Save()
{
	System::LogBas() << "Saving settings to " << ConfigFile() << std::endl;

	std::ofstream f(ConfigFile().c_str());
	if(!f.good()) throw std::runtime_error("Couldn't open file");

	f << Options::userName << " = " << pStorage_->general.userName << std::endl;
	f << Options::logSize << " = " << pStorage_->general.logSize << std::endl;
	f << Options::maxHubs << " = " << pStorage_->net.maxHubs << std::endl;
	f << Options::maxBwIn << " = " << pStorage_->net.maxBwIn / 1024 << std::endl;
	f << Options::maxBwOut << " = " << pStorage_->net.maxBwOut / 1024 << std::endl;
	f << Options::listenPort << " = " << pStorage_->net.listenPort << std::endl;
	f << Options::maxUploads << " = " << pStorage_->net.maxUploads << std::endl;
	f << Options::maxDownloads << " = " << pStorage_->net.maxDownloads << std::endl;
	f << Options::maxFiles << " = " << pStorage_->net.maxFiles << std::endl;
	f << Options::hashRate << " = " << pStorage_->share.hashRate << std::endl;
	f << Options::complete << " = " << pStorage_->general.complete << std::endl;
	f << Options::incomplete << " = " << pStorage_->general.incomplete << std::endl;
	f << Options::uploadsPerHost << " = " << pStorage_->net.uploadsPerHost << std::endl;
	f << Options::queueSize << " = " << pStorage_->net.queueSize << std::endl;
	f << Options::webuiPort << " = " << pStorage_->webui.port << std::endl;
	f << Options::webuiStyle << " = " << pStorage_->webui.style << std::endl;
	f << Options::webuiPageSize << " = " << pStorage_->webui.pageSize << std::endl;
	f << Options::telnetStyle << " = " << pStorage_->telnet.style << std::endl;
	f << Options::telnetPageSize << " = " << pStorage_->telnet.pageSize << std::endl;
	f << Options::telnetPort << " = " << pStorage_->telnet.port << std::endl;

	//firewalled
	f << Options::firewalled << " = ";
       	switch(pStorage_->net.firewalled)
	{
		case YES: f << "yes"; break;
		case NO: f << "no"; break;
		case AUTO: f << "auto"; break;
	}
	f << std::endl;

	//share
	f << Options::share << " = ";
	foreach(const std::string& folder, pStorage_->share.folders)
		f << folder << ";";
	f << std::endl;
	
	//remote ranges
	f << Options::remoteRanges << " = ";
	foreach(IpSegment s, pStorage_->general.uisegments)
	{
		if(s.First() == s.Last())
			f << s.First();
		else
			f << s.First() << "-" << s.Last();
		f << "; ";
	}
	f << std::endl;
}

void Manager::SetOptionFirewalled(const std::string& value)
{
	if(iequals(value, "yes")) pStorage_->net.firewalled = YES;
	else if(iequals(value, "no")) pStorage_->net.firewalled = NO;
	else pStorage_->net.firewalled = AUTO;
}

void Manager::SetOptionComplete(const std::string& value)
{
	pStorage_->general.complete = value;
	if(pStorage_->general.complete.empty()) pStorage_->general.complete = System::Home() + "/complete";
	if(pStorage_->general.complete[0] == '~')
		pStorage_->general.complete.replace(0, 1, Env::HomeFolder());
}

void Manager::SetOptionIncomplete(const std::string& value)
{
	pStorage_->general.incomplete = value;
	if(pStorage_->general.incomplete.empty()) pStorage_->general.incomplete = System::Home() + "/incomplete";
	if(pStorage_->general.incomplete[0] == '~')
		pStorage_->general.incomplete.replace(0, 1, Env::HomeFolder());
}

void Manager::SetOptionShare(const std::string& value)
{
	pStorage_->share.folders.clear();
	std::vector<std::string> folders;
	split(folders, value, is_any_of(";"));
	foreach(std::string f, folders)
	{
		trim(f);
		if(f.empty()) continue;
		if(f[0] == '~') f.replace(0, 1, Env::HomeFolder());
		trim_right_if(f, is_any_of("/"));
		if(!f.empty()) pStorage_->share.folders.push_back(f);
	}
}

void Manager::SetOptionRemoteRanges(const std::string& value)
{
	std::stringstream s(value);
	std::string strRange;
	pStorage_->general.uisegments.clear();
	while(std::getline(s, strRange, ';'))
	{
		trim(strRange);
		if(strRange.empty()) continue;

		Ip::Address ip1, ip2;
		const std::size_t pos = strRange.find('-');

		if(pos == std::string::npos)
		{
			if(!ip1.FromString(strRange)) 
				throw std::runtime_error("Bad ip range: " + strRange);
			ip2 = ip1;
		}
		else
		{
			if(!ip1.FromString(strRange.substr(0, pos)) || !ip2.FromString(strRange.substr(pos + 1)))
				throw std::runtime_error("Bad ip range: " + strRange);
		}

		pStorage_->general.uisegments.push_back(IpSegment(ip1, ip2));
	}
}

void Manager::SetOption(const std::string& name, const std::string& value)
{
	if(iequals(name, Options::userName)) pStorage_->general.userName = value;
	else if(iequals(name, Options::maxHubs)) pStorage_->net.maxHubs = lexical_cast<uint>(value);
	else if(iequals(name, Options::maxBwIn)) pStorage_->net.maxBwIn = 1024 * lexical_cast<uint>(value);
	else if(iequals(name, Options::maxBwOut)) pStorage_->net.maxBwOut = 1024 * lexical_cast<uint>(value);
	else if(iequals(name, Options::listenPort)) pStorage_->net.listenPort = lexical_cast<uint>(value);
	else if(iequals(name, Options::queueSize)) pStorage_->net.queueSize = lexical_cast<uint>(value);
	else if(iequals(name, Options::maxUploads)) pStorage_->net.maxUploads = lexical_cast<uint>(value);
	else if(iequals(name, Options::maxDownloads)) pStorage_->net.maxDownloads = lexical_cast<uint>(value);
	else if(iequals(name, Options::maxFiles)) pStorage_->net.maxFiles = lexical_cast<uint>(value);
	else if(iequals(name, Options::uploadsPerHost)) pStorage_->net.uploadsPerHost = lexical_cast<uint>(value);
	else if(iequals(name, Options::logSize)) pStorage_->general.logSize = lexical_cast<uint>(value);
	else if(iequals(name, Options::telnetPort)) pStorage_->telnet.port = lexical_cast<uint>(value);
	else if(iequals(name, Options::webuiPort)) pStorage_->webui.port = lexical_cast<uint>(value);
	else if(iequals(name, Options::hashRate)) pStorage_->share.hashRate = lexical_cast<uint>(value);
	else if(iequals(name, Options::webuiStyle)) pStorage_->webui.style = value.empty() ? "default" : value;
	else if(iequals(name, Options::webuiPageSize)) pStorage_->webui.pageSize = lexical_cast<uint>(value);
	else if(iequals(name, Options::telnetStyle)) pStorage_->telnet.style = value.empty() ? "default" : value;
	else if(iequals(name, Options::telnetPageSize)) pStorage_->telnet.pageSize = lexical_cast<uint>(value);
	else if(iequals(name, Options::remoteRanges)) SetOptionRemoteRanges(value);
	else if(iequals(name, Options::share)) SetOptionShare(value);
	else if(iequals(name, Options::complete)) SetOptionComplete(value);
	else if(iequals(name, Options::incomplete)) SetOptionIncomplete(value);
	else if(iequals(name, Options::firewalled)) SetOptionFirewalled(value);
	else throw std::runtime_error("Unknown option: " + name); 
}

} //namespace Settings


