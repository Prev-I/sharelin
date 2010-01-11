/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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

#ifndef PAYLOAD_HPP
#define PAYLOAD_HPP

#include <vector>
#include <boost/type_traits/is_pod.hpp>
#include <algorithm>
#include <stdexcept>

namespace G2
{
	class Payload: public std::vector <char>
	{
		public:
		
		class Error: public std::runtime_error
		{
			public:
			Error(): std::runtime_error("Bad range requested") {};
		};

		template <typename T> 
		void read(T iter, std::size_t nBytes, std::size_t offset = 0) const
		{
			if(nBytes + offset > size())
				throw Error();
			std::copy(begin() + offset, begin() + offset + nBytes, iter);
		}

		template <class C>
		C read_pod(std::size_t offset = 0) const
		{
			BOOST_STATIC_ASSERT(boost::is_pod<C>::value);
			C n();
			read(static_cast<char*>(&n), sizeof(C), offset);
			return n;
		}

		template <typename T> 
		void write(T iBegin, T iEnd)
		{
			insert(end(), iBegin, iEnd);
		}

		template <class C>
		void write_pod(C pod)
		{
			BOOST_STATIC_ASSERT(boost::is_pod<C>::value);
			const char* p = (char*)(&pod);
			write(p, p + sizeof(pod));
		}

		const char* data() const
		{ 
			if(empty())
				throw Error();
			return &*begin(); 
		}
	};
}

#endif //PAYLOAD_HPP
