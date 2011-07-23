/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#include <cstdlib>
#include <algorithm>

#include "guid.hpp"

Guid& Guid::operator=(const Guid& g)
{
	if(&g != this) copyFrom(g);

	return *this;
}

void Guid::clear()
{
	for(int i = 0; i < 16; ++i)
		bytes_[i] = 0;
}

Guid::Guid(const char* p)
{
	assign(p);
}

void Guid::generate()
{
	for(int i = 0; i < 16; ++i)
		bytes_[i] = std::rand() & 0xFF;
}

void Guid::copyFrom(const Guid& g)
{
	for(int i = 0; i < 16; ++i)
		bytes_[i] = g.bytes_[i];
}

bool Guid::empty() const 
{
	return !(
			bytes_[0] || bytes_[1] || bytes_[2] || bytes_[3] ||
			bytes_[4] || bytes_[5] || bytes_[6] || bytes_[7] ||
			bytes_[8] || bytes_[9] || bytes_[10] || bytes_[11] ||
			bytes_[12] || bytes_[13] || bytes_[14] || bytes_[15]
		);
}	

bool operator< (const Guid& g1, const Guid& g2)
{
	return std::lexicographical_compare(g1.get(), g1.get() + 16, g2.get(), g2.get() + 16);
}

bool operator== (const Guid& g1, const Guid& g2)
{
	return std::equal(g1.get(), g1.get() + 16, g2.get());
}

bool operator!= (const Guid& g1, const Guid& g2)
{
	return !(g1 == g2);
}

