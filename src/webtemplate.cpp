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

#include "webtemplate.h"
#include "misc.h"
#include <sstream>
#include <fstream>

const int MAX_DEEP = 10;
const int MAX_TEMPLATE_SIZE = 120 * 1024;

std::string Template::root_dir;

void Template::Set(const std::string& text_)
{
	lines.clear();
	lines.push_back(text_);
}

bool Template::LoadChain(const std::string& name, int deep)
{
	if(deep > MAX_DEEP) return false;
	
	std::ifstream f((root_dir + name).c_str());
	if(!f.good()) return false;
	
	std::string line;
	while(std::getline(f, line)) {
		line = Trim(line);
		if(LeftMatch(line, "#include ")) {
			if(!LoadChain(Trim(line.substr(line.find(' '))), deep + 1)) {
				line = "Error: " + line;
				break;
			}
		}
		else lines.push_back(line);
	}
	
	return true;
}

void Template::SetRootDir(const std::string& dir)
{
	root_dir = dir + "/";
}


bool Template::Load(const std::string& fname)
{
	return LoadChain(fname);
}

void Template::Add(const std::string& key, const std::string& value)
{
	values[key].push_back(value);
}

void Template::Add(const std::string& key, int value)
{
	Add(key, ToString(value));
}

void Template::Add(const std::string& key, const Template& tpl)
{
	Add(key, tpl.Get());
}

void Template::ClearValues()
{
	values.clear();
}

std::string Template::OnLine(const std::string& str) const
{

	std::string out;
	std::string::size_type offset = 0;
	while(offset < str.size()) {
		std::string::size_type pos = str.find("$", offset);
		
		if(pos == std::string::npos || pos + 1 == str.size()) {
			out += str.substr(offset);
			break;
		}
		
		if(pos > offset) out += str.substr(offset, pos - offset);
		
		//go to the end of var
		uint i;
		for(i = pos + 1; i < str.size() && (str[i] == '_' || isalnum(str[i])); i++);
		
		std::string name = str.substr(pos + 1, i - pos - 1);
		
		if(i < str.size() && str[i] == ' ') i++; //if we are on space, let's eat one
		
		offset = i;
		
		//substituting
		if(name == "FANCY") {
			out += color.Get();
		}
		else {
			out += GetValue(name);
		}
	}
	return out;
}

std::string Template::GetValue(const std::string& key) const
{
	std::map <std::string, Val>::const_iterator v = values.find(key);
	if(v == values.end() || array_index >= v->second.size())
		throw bad_expression(key, "Out of range");
	
	return v->second[array_index];
		
}

bool Template::Evaluate(std::string expr) const
{
	//Forms:
	//#var
	//#var @ val:=const
	
	std::string var, val, op, varval;
	std::string::size_type i = 0, offset = 0;
	expr = Trim(expr);
	while(i < expr.size() && (isalnum(expr[i]) || expr[i] == '_' || expr[i] == '$')) i++;
	if(i < 2) throw bad_expression(expr, "Error");
	var = expr.substr(1, i-1);
	while(i < expr.size() && expr[i] == ' ') i++; //spaces eater;
	offset = i;
	while(i < expr.size() && !(isalnum(expr[i]) || expr[i] == ' ' || expr[i] == '_')) i++;
	if(offset != expr.size()) op = expr.substr(offset, i - offset);
	while(i < expr.size() && expr[i] == ' ') i++; //spaces eater;
	if(i < expr.size()) val = expr.substr(i);
	
	
	if(var.empty())
		throw bad_expression(expr, varval);
	
	//if we are not in the loop and template is just checking if var is defined
	if(op.empty() && val.empty() && values.find(var) == values.end() && array_index == 0)
		return false;
	
	varval = GetValue(var);
	
	if(op.empty() && val.empty()) { //bool evaluation
		val = GetValue(var);
		return !val.empty() && val != "0";
	}
	else {
		if(op.empty() || val.empty()) throw bad_expression(expr, "Missing operator or right-hand operand");
		if(op == "=") return varval == val;
		else if(op == "!=") return varval != val;
		else throw bad_expression(expr, "Bad operator");
	}
	return false;
}

std::string Template::Get() const
{
	const int no_for = -1;
	std::string out;
	int for_index = no_for;
	array_index = 0;
	std::string for_buf;
	for(uint i = 0; i < lines.size(); i++) {
		const std::string& line = lines[i];
		try{
		if(line == "#foreach"){
			if(for_index == no_for) {
				//end_of_array = false;
				array_index = 0;
				for_index = i;
				for_buf.clear();
			}
			else {
				out += "Error: nested #foreach. Line: " + ToString(i) + '\n';
			}
		}
		else if(line == "#endfor") {
			out += for_buf;
			for_buf.clear();
			array_index++;
			i = for_index;
		}
		else if(LeftMatch(line, "#if") || LeftMatch(line, "#else")) {
			if(LeftMatch(line, "#if") && Evaluate(line.substr(3))) continue; //Go into IF
			
			int balance = 0;
			i++;
			for(; i < lines.size(); i++) {
				if(LeftMatch(lines[i], "#if")) balance++;
				else if (lines[i] == "#endif") {
					if(balance == 0) break;
					balance--;
				}
				else if (lines[i] == "#else" && balance == 0)
					break;
			}
		}
		else if(line == "#fancy" || line == "#fancy dark") color.Reset(true);
		else if(line == "#fancy light") color.Reset(false);
		else if(line == "#endif") continue;
		else {
			if(for_index == no_for) out += OnLine(line);
			else for_buf += OnLine(line);
		}
		out += '\n';		
		}
		catch (bad_expression reason) {
			//if in for, go to endfor, else return
			if(for_index != no_for) {
				while(i < lines.size() && lines[i] != "#endfor") i++;
				array_index = 0;
				for_index = no_for;
			}
			else {
				return reason.msg + " Line: " + line;
			}
		}
	}
	return out;
}	

void Template::LoadConf()
{
	std::ifstream conf((root_dir + "template.conf").c_str());
	std::string line;
	while(std::getline(conf, line)) {
		std::stringstream ss(line);
		std::string name, val;
		
		std::getline(ss, name, '=');
		std::getline(ss, val);
		
		name = ToLower(Trim(name));
		val = Trim(val);
		
		if(name == "fancylight") color.color_light = val;
		else if(name == "fancydark") color.color_dark = val;
	} 
}

Template::Template()
{
	LoadConf();
}

Template::Template(const std::string& fname)
{
	LoadConf();
	if(!Load(fname))
		Set("Failed to load template: " + fname);
}

