/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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

#ifndef COMMAND_HPP
#define COMMAND_HPP

#include <string>
#include <stdexcept>
#include <sstream>
#include <map>
#include "tag.hpp"

namespace Ui {

class Command
{
	private:
	typedef std::map <Tags::Type, std::string> ParamsContainer;
	ParamsContainer parameters_;
	Tags::Type command_;

	public:
	class Error: public std::runtime_error
	{
		public:
		Error(const std::string& s): std::runtime_error("Command error: " + s) {}
		Error(Tags::Type tag): std::runtime_error(StaticName::ToString(tag)) {}
	};

	void FromString(const std::string& s, char sep = ' ');	
	void FromString(const std::string& sCmd, const std::string& sParams, char sep = ' ');
	bool HasTag(Tags::Type tag) const;
	bool HasValue(Tags::Type tag) const;

	Tags::Type Cmd() const { return command_; } 
	std::string Get(Tags::Type tag) const;

	template <class T>
	T Get(Tags::Type tag) const
	{
		ParamsContainer::const_iterator i = parameters_.find(tag);

		if(i == parameters_.end()) 
			throw Error(tag);

		std::stringstream s(i->second);

		T result;
		if(!(s >> result)) 
			throw Error(tag);

		return result;
	}
};

} //namespace ui

#endif //COMMAND_HPP

