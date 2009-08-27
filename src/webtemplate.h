/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov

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

#ifndef WEBTEMPLATE_H
#define WEBTEMPLATE_H

#include <string>
#include <fstream>
#include <vector>
#include <map>
#include "types.h"
#include <sstream>
#include "misc.h"
	
class FancyColor {
	bool flag;
	
public:
	std::string color_light;
	std::string color_dark;
	void Reset(bool dark = true) { flag = dark; }

	std::string Get()
	{
		flag = !flag;
		return flag ? color_light : color_dark; //"#FAFAFA" : "#DFDFDF";
	}

	FancyColor() { Reset(); }	
};
	

class Template {
	
	struct bad_expression {
		bad_expression(const std::string& expr, const std::string& m) {
			msg = m + "(" + expr + ")";
		}
		std::string msg;
	};
	
	std::vector<std::string> lines;
	typedef std::vector <std::string> Val;
	std::map <std::string, Val> values;
	bool LoadChain(const std::string& name, int deep = 0);
	static std::string root_dir;
	std::string OnLine(const std::string& str) const;
	mutable FancyColor color;
	mutable uint array_index;
	bool Evaluate(std::string expr) const;
	std::string GetValue(const std::string& key) const;

public:
	Template();
	Template(const std::string& fname);
	
	void LoadConf();
	static void SetRootDir(const std::string& dir);
	
	void Set(const std::string& data_);
	bool Load(const std::string& fname);
	template <typename T>
		void Add(const std::string& key, const T& value)
		{
			std::stringstream tmp;
			tmp << value;
			values[key].push_back(tmp.str());
		}
		
/*	void Add(const std::string& key, const std::string& val)
	{
		values[key].push_back(val);
	}
	void Add(const std::string& key, int val)
	{
		Add(key, ToString(val));
	}
*/				
	void Add(const std::string& key, const Template& tpl);
	std::string Get() const;
	void ClearValues();
};

#endif //WEBTEMPLATE_H
