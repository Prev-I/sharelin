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
#include <fstream>
#include <string>
#include <stdexcept>
#include <map>

#include <boost/lexical_cast.hpp>
#include <boost/algorithm/string.hpp>

#include "settings/manager.hpp"
#include "settings/defs.hpp"
#include "configurer.hpp"
#include "env.hpp"
#include "identity.hpp"
#include "stringalgo.hpp"

using boost::lexical_cast;
using boost::bad_lexical_cast;
using boost::trim_copy;
using boost::trim;
using boost::iequals;
using StringAlgo::Split2;

namespace Configurer
{
typedef std::map<std::string, std::string> Options;
	/*

template <typename T> 
void Set(T& opt, const std::string& message)
{
	opt = Input(message, opt);
}

void Configurer::Start()
{
	try
	{

	
	std::ifstream
	Settings::Storage s = *mgr.GetStorage();
	SetupOptions(s);
	mgr.SetStorage(s);
	mgr.Save();
}

void Configurer::SetupOptions(Settings::Storage& s)
{
	std::cout << "General settings" << std::endl;
	Set(s.general.userName, "User name");
}
*/
template <typename T> 
T Input(const std::string& message, const T& def)
{
	for(;;)
	{
		try
		{
			std::string s;
			std::cout << message << " [" << def << "]: ";
			std::getline(std::cin, s);
			if(s.empty()) return def;
			const T r = lexical_cast<T>(trim_copy(s));
			return r;
		}
		catch(bad_lexical_cast&)
		{
			std::cout << "Type mismatch. Please enter again." << std::endl;
		}
	}
}

void LoadOptions(Options& opts)
{
	const std::string config = Env::HomeFolder() + "/" + std::string(Ident::homeFolder) + "/sharelin.conf";
	std::ifstream f(config.c_str());
	if(!f) throw std::runtime_error("Couldn't open configuration file: " + config);
	std::string line;
	while(std::getline(f, line))
	{
		trim(line);
		if(line.empty() || line[0] == '#') continue;
		try
		{
			std::string left;
			std::string right;
			Split2(line, "=", left, right);
			opts[left] = right;
		}
		catch(std::exception&)
		{
		}
	}
}

std::string GetMessage(const std::string& m)
{
	using namespace Settings::Options;
	if(iequals(m, userName)) return "User name";
	else return m;
}

void Setup(Options& opts)
{
	for(Options::iterator i = opts.begin(); i != opts.end(); ++i)
	{
		i->second = Input(GetMessage(i->first), i->second);
	}

}

void Run()
{
	try
	{
		std::cout << "Please set the following options. The value in square brackets is default." << std::endl; 
		std::cout << "Accept it by pressing enter or enter new value." << std::endl;

		Settings::Manager mgr;
		mgr.Start();
		mgr.Save();

		Options opts;
		LoadOptions(opts);
		Setup(opts);
	}
	catch (std::exception& e)
	{
		std::cout << "Couldn't configure because of error: " << e.what() << std::endl;
	}
}

} //namespace Configurer

