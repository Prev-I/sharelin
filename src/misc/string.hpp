/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov <wieldar@gmail.com>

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

#ifndef STRING_HPP
#define STRING_HPP

#include <string>
#include <algorithm>
#include <iterator>
#include <sstream>

namespace String
{
	bool StartsWith(const std::string& big, const std::string& small);

	template <typename T> 
	void ExtractKeywords(std::string str, T out)
	{
		struct TooShort
		{
			bool operator()(const std::string& s) { return s.size() < 2; }
		};

		//std::replace_if(str.begin(), str.end(), std::not1(std::ptr_fun(::isalnum)), ' ');
		//std::remove_copy_if(std::istream_iterator<std::string>(str), std::istream_iterator<std::string>(), out, TooShort());
	}

	template <typename T>
	std::string ToString(const T& val)
	{
		std::stringstream s;
		s << val;
		return s.str();
	}
}

#endif //STRING_HPP

