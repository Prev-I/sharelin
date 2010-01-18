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
	while(*p && *p == sep) ++p; //Skip spaces
	std::string s;
	if(*p)
	{
		bool subtext = *p == '"';
	
		if(subtext) ++p;

		//while not end of string and *p != separator 
		while(*p) 
		{
			if(*p == '\\' && *(p + 1)) //if backslash, use the symbol after it
				s += *(++p);
			else s += *p;
		
			++p;
		
			if(*p == 0) break;
		
			if(subtext && *p == '"') 
			{
				++p;
				break;
			}
		
			if(!subtext && (*p == sep || *p == '='))
				break;
		}
	
		while(*p && *p == sep) ++p; //Skip spaces
	}
	
	return s;
}

void UI::Command::FromString(const std::string& sCmd, const std::string& sParams, char sep)
{
	if(sCmd.empty() || sCmd.size() > 8)
		throw Error(sCmd);

	command_ = StaticName::FromString(boost::to_lower_copy(sCmd));

	parameters_.clear();

	const char* p = sParams.c_str();

	while(*p)
	{
		std::string strParam = ReadStringItem(p, sep);
		if(strParam.empty() || strParam.size() > 8)
			throw Error(sParams);

		std::string strVal;
		if(*p && *p == '=')
		{
			++p;
			if(*p)
			{
				if(*p != sep)
					strVal = ReadStringItem(p, sep);
				else
					++p;
			}
		}

		parameters_[StaticName::FromString(boost::to_lower_copy(strParam))] = strVal;
	}
}

void UI::Command::FromString(const std::string& s, char sep)
{
	if(s.empty()) throw Error(s);

	std::string::size_type pos = s.find(sep);

	if(pos < s.size())
		FromString(s.substr(0, pos), s.substr(pos + 1), sep);
	else 
	{
		if(s.size() > 8) throw Error(s);
		command_ = StaticName::FromString(boost::to_lower_copy(s));
	}
}

bool UI::Command::Has(UI::Tag::Type tag) const
{
	return parameters_.find(tag) != parameters_.end();
}

bool UI::Command::IsFlag(UI::Tag::Type tag) const
{
	ParamsContainer::const_iterator i = parameters_.find(tag);
	if(i == parameters_.end())
		throw Error(tag);

	return i->second.empty();
}

std::string UI::Command::Param(UI::Tag::Type tag) const
{
	ParamsContainer::const_iterator i = parameters_.find(tag);
	if(i == parameters_.end())
		throw Error(tag);

	return i->second;
}

