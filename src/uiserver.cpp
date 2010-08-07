/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#include <boost/bind.hpp>

#include "uiserver.hpp"
#include "webuiclient.hpp"
#include "system.hpp"
#include "settings.hpp"
#include "ui/tag.hpp"
#include "filesystem.hpp"
#include "foreach.hpp"

using FileSystem::Exists;

std::string UiServerInternals::FindStyle(const std::string& style, const std::string& parent)
{
	const std::string path = parent + "/" + style;
	std::set<std::string> paths;
	paths.insert(System::Home());
	paths.insert("/usr/local/share/sharelin");
	paths.insert("/usr/share/sharelin");
#ifdef DEFAULT_ROOT
	paths.insert(std::string(DEFAULT_ROOT) + "/share/sharelin");
#endif

	std::string root;

	for(std::set<std::string>::iterator i = paths.begin(); i != paths.end(); ++i)
	{
		const std::string s = *i + "/" + path;
		System::LogBas() << "Searching style '" << style << "' in " << s << " => ";
		if(Exists(s))
		{
			System::Log() << "Found" << std::endl;
			root = s;
			break;
		}
		else System::Log() << "Not found" << std::endl;
	}

	return root;
}


