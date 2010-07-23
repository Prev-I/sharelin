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

#include "template.hpp"
#include <sstream>
#include <fstream>
#include <boost/algorithm/string.hpp>
#include <iostream>

namespace Ui {

Template::Template(const std::string& fname)
{
	Load(fname);
}

void Template::LoadChain(const std::string& fname, int depth)
{
	std::string root;
	if(fname.find('/') != std::string::npos)
		root = fname.substr(0, fname.find_last_of('/'));

	if(depth > MAX_DEPTH) 
		throw Error("Too deep");
	
	std::ifstream f(fname.c_str());
	if(!f.good()) 
		throw Error("Template not found: " + fname);
	
	std::string line;
	while(std::getline(f, line)) 
	{
		boost::trim(line);
		if(boost::istarts_with(line, "#include ")) 
			LoadChain(root + "/" + boost::trim_copy(line.substr(line.find(' '))), depth + 1);
		else 
			PutLine(line);
	}
}

void Template::Print() const
{
	for(Values::const_iterator i = values_.begin(); i != values_.end(); ++i)
	{
		std::cout << i->first << " (" << i->second.size() << ") : ";
		for(unsigned int ii = 0; ii < i->second.size(); ++ii)
			std::cout << i->second[ii] << " ";
		std::cout << std::endl;
	}
}

bool Template::Load(const std::string& fname)
{
	try
	{
		LoadChain(fname);
		name_ = fname;
	}
	catch(Error& err)
	{
		std::cout << "FIXME: template: " << err.what() << std::endl;
		lines_.push_back("Failed to load template: " + fname);
		return false;
	}
	return true;
}

void Template::ClearValues()
{
	values_.clear();
}

std::string Template::OnLine(const std::string& str, Variables& vars) const
{

	std::string out;
	std::string::size_type offset = 0;
	while(offset < str.size()) 
	{
		std::string::size_type pos = str.find("$", offset);
		
		if(pos == std::string::npos || pos + 1 == str.size()) 
		{
			out += str.substr(offset);
			break;
		}
		
		if(pos > offset) 
			out += str.substr(offset, pos - offset);
		
		//go to the end of var
		uint i;
		for(i = pos + 1; i < str.size() && ((i == pos + 1 && str[i] == '$') || str[i] == '_' || std::isalnum(str[i])); ++i);
		
		std::string name = str.substr(pos + 1, i - pos - 1);
		
		if(i < str.size() && str[i] == ' ') ++i; //if we are on space, let's eat one
		
		offset = i;
		
		//substituting
		if(name == "FANCY") 
			out += vars.color.Get();
		else 
			out += GetValue(name, vars);
	}
	return out;
}

std::string Template::GetValue(std::string key, Variables& vars) const
{
	if(key.empty() || key == "$") throw Error("Variable name is empty");

	const bool isArray = key[0] != '$';

	if(!isArray) key.erase(0, 1);

	Values::const_iterator i = values_.find(key);
	if(i == values_.end()) throw Error(key, "Out of range");
	if(isArray)
	{
		if(vars.arrayIndex >= i->second.size())
			throw Error(key, "Out of range");
		
		return i->second[vars.arrayIndex];
	}
	else return i->second[0];
}

bool Template::Evaluate(std::string expr, Variables& vars) const
{
	//Forms:
	//#var
	//#var @ val:=const
	
	std::string var, val, op, varval;
	std::string::size_type i = 0, offset = 0;
	boost::trim(expr);

	//while on alnum or _ or $
	while(i < expr.size() && (std::isalnum(expr[i]) || expr[i] == '_' || expr[i] == '$')) ++i;

	if(i < 2) 
		throw Error(expr, "Error");

	var = expr.substr(1, i - 1);

	while(i < expr.size() && expr[i] == ' ') ++i; //space eater

	offset = i;

	while(i < expr.size() && !(isalnum(expr[i]) || expr[i] == ' ' || expr[i] == '_')) ++i;

	if(offset != expr.size()) 
		op = expr.substr(offset, i - offset);
	while(i < expr.size() && expr[i] == ' ') ++i; //space eater

	if(i < expr.size()) 
		val = expr.substr(i);
	
	if(var.empty())
		throw Error(expr, varval);
	
	//if we are not in the loop and template is just checking if var is defined
	if(op.empty() && val.empty() && values_.find(var) == values_.end() && vars.arrayIndex == 0)
		return false;
	
	varval = GetValue(var, vars);
	
	//bool evaluation
	if(op.empty() && val.empty()) 
	{ 
		val = GetValue(var, vars);
		return !val.empty() && val != "0";
	}
	else 
	{
		if(op.empty() || val.empty()) 
			throw Error(expr, "Missing operator or right-hand operand");
		if(op == "=") 
			return varval == val;
		else if(op == "!=") 
			return varval != val;
		else 
			throw Error(expr, "Bad operator");
	}
	return false;
}

void Template::DebugHang(std::string& out, uint n) const
{
	out = "Template " + name_ + " caused infinite loop. Check all variables in #foreach instructions. Loop: ";
	if(n >= lines_.size()) return;

	uint first = n;
	uint last = n;

	while(lines_[first] != "#foreach")
	{
		if(first == 0) break;
		--first;
	}

	while(lines_[last] != "#endfor")
	{
		if(last == lines_.size() - 1) break;
		++last;
	}

	for(uint i = first; i <= last; ++i) out += lines_[i];
}

void Template::Format(std::string& out) const
{
	const int NO_FOR = -1;

	Variables vars;

	out.clear();
	std::string forBuf;
	int forIndex = NO_FOR;
	const uint ITERATIONS_LIMIT = 1000 * 1000;
	uint iterationsCount = 0;

	for(uint i = 0; i < lines_.size(); i++) 
	{
		++iterationsCount;
		if(iterationsCount > ITERATIONS_LIMIT)
		{
			DebugHang(out, i);
			break;
		}

		const std::string& line = lines_[i];
		try
		{
			if(line == "#foreach")
			{
				if(forIndex == NO_FOR) 
				{
					vars.arrayIndex = 0;
					forIndex = i;
					forBuf.clear();
				}
				else out += "Error: nested #foreach: " + line + '\n';
			}
			else if(line == "#endfor") 
			{
				out += forBuf;
				forBuf.clear();
				vars.arrayIndex++;
				i = forIndex;
			}
			else if(boost::istarts_with(line, "#if") || boost::istarts_with(line, "#else")) 
			{
				if(boost::istarts_with(line, "#if") && Evaluate(line.substr(3), vars)) continue; //Go into IF
			
				int balance = 0;
				++i;
				for(; i < lines_.size(); ++i) 
				{
					if(boost::istarts_with(lines_[i], "#if")) 
						++balance;
					else if (lines_[i] == "#endif") 
					{
						if(balance == 0) break;

						--balance;
					}
					else if (lines_[i] == "#else" && balance == 0)
						break;
				}
			}
			else if(boost::istarts_with(line, "#fancycolor"))
			{
				std::stringstream s(line);
				std::string fc;
				std::string c1;
				std::string c2;
				if(s >> fc >> c1 >> c2)
					vars.color.Reset(c1, c2);
				else
					out += "Error: bad fancy color: " + line + '\n';   
			}
			else if(line == "#endif") continue;
			else 
			{
				if(forIndex == NO_FOR) 
					out += OnLine(line, vars);
				else forBuf += OnLine(line, vars);
			}
			out += '\n';		
		}
		catch (Error& err) 
		{
			//if in for, go to endfor, else return
			if(forIndex != NO_FOR) 
			{
				while(i < lines_.size() && lines_[i] != "#endfor") ++i;
				vars.arrayIndex = 0;
				forIndex = NO_FOR;
			}
			else 
				out = std::string(err.what()) + " Line: " + line;
		}
	}
}	


} //namespace Ui
