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

#ifndef BINCODE_HPP
#define BINCODE_HPP

#include <stdexcept>

namespace BinCode {

class Error: public std::runtime_error
{
public:
	Error(const std::string& err): std::runtime_error(err) {}
};

template <class Coder, typename IteratorIn, typename IteratorOut>
void Encode(IteratorIn begin, IteratorIn end, IteratorOut out)
{
	Coder c;
	for(IteratorIn i = begin; i != end; ++i)
		c.Encode(*i, out++);
	c.FinishEncode(out);
}

template <class Coder, typename IteratorIn, typename IteratorOut>
void Decode(IteratorIn begin, IteratorIn end, IteratorOut out)
{
	Coder c;
	for(IteratorIn i = begin; i != end; ++i)
		c.Decode(*i, out++);
	c.FinishDecode(out);
}

} //namespace BinCode 

#include "hex.hpp"

#endif //BINCODE_HPP

