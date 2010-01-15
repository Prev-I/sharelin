/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#include "command.hpp" 
#include <boost/algorithm/string.hpp>

inline std::string ReadStringItem(const char*& p, char sep) 
{
	while(*p == sep) p++; //Skip spaces
	bool subtext = *p == '"';
	
	if(subtext) p++;
	
	std::string s;
	
	//while not end of string and *p != separator 
	while(*p) {
		if(*p == '\\' && *(p + 1)) //if backslash, use the symbol after it
			s += *(++p);
		else
			s += *p;
		
		p++;
		
		if(*p == 0) break;
		
		if(subtext && *p == '"') {
			p++;
			break;
		}
		
		if(!subtext && (*p == sep || *p == '='))
			break;
	}
	
	while(*p == sep) p++; //Skip spaces
	
	return s;
}

void ui::Command::FromString(const std::string& sCmd, const std::string& sParams, char sep)
{
	command_ = sCmd;

	parameters_.clear();

	const char* p = sParams.c_str();

	while(*p)
	{
		std::string strParam = ReadStringItem(p, sep);
		if(strParam.empty())
			throw Error(sParams);

		std::string strVal;
		if(*p == '=')
		{
			++p;
			if(*p != sep)
				strVal = ReadStringItem(p, sep);
			else
				++p;
		}

		parameters_[boost::to_lower_copy(strParam)] = strVal;
	}
}

void ui::Command::FromString(const std::string& s, char sep)
{
	if(s.empty())
		throw Error(s);

	std::string::size_type pos = s.find(sep);

	if(pos < s.size())
		FromString(s.substr(0, pos), s.substr(pos + 1), sep);
	else 
		command_ = s;
}

bool ui::Command::Has(const std::string& param) const
{
	return parameters_.find(boost::to_lower_copy(param)) != parameters_.end();
}

bool ui::Command::IsFlag(const std::string& param) const
{
	ParamsContainer::const_iterator i = parameters_.find(boost::to_lower_copy(param));
	if(i == parameters_.end())
		throw Error(param);

	return i->second.empty();
}

std::string ui::Command::Param(const std::string& param) const
{
	ParamsContainer::const_iterator i = parameters_.find(boost::to_lower_copy(param));
	if(i == parameters_.end())
		throw Error(param);

	return i->second;
}

