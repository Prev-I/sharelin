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

#ifndef COMMAND_HPP
#define COMMAND_HPP

#include <string>
#include <stdexcept>
#include <sstream>
#include <map>

namespace ui
{
	class Command
	{
		private:
		typedef std::map <std::string, std::string> ParamsContainer;
		ParamsContainer parameters_;
		std::string command_;

		public:
		class Error: public std::runtime_error
		{
			public:
			Error(const std::string& s): std::runtime_error("Command error: " + s) {}
		};

		void FromString(const std::string& s, char sep = ' ');	
		void FromString(const std::string& sCmd, const std::string& sParams, char sep = ' ');
		bool Has(const std::string& param) const;
		bool IsFlag(const std::string& param) const;

		std::string Cmd() const { return command_; } 
		std::string Param(const std::string& param) const;

		template <class T>
		T Param(const std::string& param) const
		{
			if(!Has(param)) 
				throw Error(param);

			std::stringstream s(parameters_[param]);

			T result;
			if(!(s >> result)) 
				throw Error(param);

			return result;
		}

	};
}


#endif //COMMAND_HPP

