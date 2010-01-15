/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009 Andrey Stroganov <wieldar@gmail.com>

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

#ifndef TEMPLATE_HPP
#define TEMPLATE_HPP

#include <string>
#include <fstream>
#include <vector>
#include <map>
#include <sstream>
#include <stdexcept>
#include "fancycolor.hpp"
	
namespace UI
{
	class Template 
	{
	public:
		Template();
		Template(const std::string& fname);
		bool Load(const std::string& fname);
		std::string Format() const;
		void ClearValues();

		template <typename T>
		void Put(const std::string& key, const T& value)
		{
			std::stringstream tmp;
			tmp << value;
			values[key].push_back(tmp.str());
		}
		
	private:
		class Error: public std::runtime_error
		{
			public:
			Error(const std::string& err): std::runtime_error(err) {}	
		};
		
		struct Variables
		{
			Variables(): forIndex(0) {}
			int forIndex;
			FancyColor color;
		};

		enum {MAX_DEPTH = 5};
		enum {MAX_SIZE = 100 * 1024};
	
		bool LoadChain(const std::string& name, int depth = 0);
		std::string OnLine(const std::string& str, Variables& vars) const;
		bool Evaluate(std::string expr, Variables& vars) const;
		std::string GetValue(const std::string& key, Variables& vars) const;

		typedef std::vector <std::string> Array;
		typedef std::map <std::string, Array> Values;
		std::vector<std::string> lines_;
		Values values_;
	};

}

#endif //TEMPLATE_HPP
